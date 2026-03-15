/*
 * ============================================================
 * FILE:    main.cpp
 * PROJECT: Tiny Physical Chatbot
 * BOARD:   ESP32 DevKitC (WROOM-32D)
 * DATE:    2026-03-05
 * ============================================================
 *
 * WHAT THIS FILE DOES:
 * ESP32 firmware for the Tiny Physical Chatbot. Runs a serial + web HTTP
 * chat interface routed through a shared chatbot pipeline (lib/chatbot_logic).
 * Optional LLM relay via WiFi API (set LLM_RELAY_ENABLED=1 below).
 * AI bootstrap synthetic inference runs every 3s to exercise the pipeline.
 * DFPlayer Mini wiring retained for future TTS audio output.
 *
 * Audio intent mapping:
 *   - /01 = greeting tracks
 *   - /02 = goodbye tracks
 *
 * HARDWARE NEEDED:
 *   - ESP32 DevKitC connected via USB
 *   - (Optional) DFPlayer Mini on GPIO16/17, speaker, prepared microSD
 *
 * WIRING SUMMARY:
 *   GPIO16 → DFPlayer TX pin  (only needed if testing audio)
 *   GPIO17 → DFPlayer RX pin  (only needed if testing audio)
 *   5V     → DFPlayer VCC     (must be 5V - not 3.3V)
 *   GND    → All module GNDs
 *
 * TO BUILD:   pio run  (from repo root)
 * TO UPLOAD:  pio run --target upload
 * TO MONITOR: pio device monitor   (115200 baud)
 * ============================================================
 */

// ─── Library Includes ─────────────────────────────────────────────────────────
//
// In PlatformIO (unlike the Arduino IDE), we must explicitly include Arduino.h.
// This gives us access to all the standard Arduino functions like pinMode(),
// digitalRead(), millis(), and random().
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

// HardwareSerial lets us use the ESP32's second built-in serial port (UART1)
// for communicating with the DFPlayer. We need this because the first serial
// port (UART0) is already occupied by the USB debug connection.
#include <HardwareSerial.h>

// The official DFRobot library for controlling the DFPlayer Mini.
// It provides simple functions like .volume(), .playFolder(), .begin() that
// hide the complexity of the raw serial command protocol underneath.
#include <DFRobotDFPlayerMini.h>

// Pure decision helpers used by both firmware and host-side unit tests.
#include <doorbell_logic.h>
#include <ai_engine.h>
#include <chatbot_logic.h>

// ─── Timing Constants ─────────────────────────────────────────────────────────
//
// Some DFPlayer boards boot slower on cold power than they do after a USB
// serial reset. If init fails in setup(), keep retrying in loop() so the
// doorbell can recover and start audio without manual serial reconnect.
#define DFPLAYER_RETRY_MS 5000
#define MANUAL_TRIGGER_COOLDOWN_MS 1500
#define SERIAL_COMMAND_MAX_CHARS 48
#define CHAT_RESPONSE_MAX_CHARS 512
#define WEB_CHAT_ENABLED 1
#define WEB_SERVER_PORT 80
#define WEB_AP_SSID "TinyChatbot-ESP32"
#define WEB_AP_PASSWORD "tinychat123"

// ─── LLM Relay Config ─────────────────────────────────────────────────────────
//
// Set WIFI_STA_SSID + WIFI_STA_PASSWORD to join your existing network.
// Set LLM_RELAY_ENABLED=1 and LLM_ENDPOINT_URL to forward chat messages
// to a local Ollama or any OpenAI-compatible /v1/chat/completions endpoint.
// Leave LLM_API_KEY empty if the server needs no Authorization header.
#define WIFI_STA_SSID "NetComm 1228"  // e.g. "MyHomeWifi"  — leave empty for AP-only
#define WIFI_STA_PASSWORD "cocomelon"  // Your WiFi password
#define LLM_RELAY_ENABLED 1     // Set to 1 to enable HTTP LLM relay
#define LLM_ENDPOINT_URL "http://10.0.0.3:11434/v1/chat/completions"
#define LLM_MODEL "qwen3.5:0.8b" // Model name sent in the request body
#define LLM_API_KEY ""          // Bearer token; leave empty for local Ollama

// ─── Audio Constants ──────────────────────────────────────────────────────────
//
// Single-sensor bench testing uses intent simulation so we can validate both
// greeting and goodbye folders before adding the second direction sensor.
// Folder mapping:
//   /01 -> greetings (entry)
//   /02 -> goodbyes (exit)
#define VOLUME 5 // 0-30; lowered slightly for closer-range bench testing

// Single-sensor intent simulation mode.
// - GREETING_ONLY: every trigger uses folder 01
// - GOODBYE_ONLY: every trigger uses folder 02
// - ALTERNATE: triggers alternate greeting/goodbye (best for bench testing both)
#define SINGLE_SENSOR_INTENT_MODE SINGLE_SENSOR_INTENT_ALTERNATE

// SD hot-plug handling: after card insert/online events, wait before querying
// file counts so clone modules can finish re-indexing without locking up.
#define CARD_EVENT_REFRESH_DELAY_MS 3000
#define CARD_EVENT_UART_QUIET_MS 1000

// AI bootstrap mode: run synthetic inference periodically so AI telemetry
// works before microphone/speaker/camera hardware is connected.
#define AI_BOOTSTRAP_ENABLED 1
#define AI_BOOTSTRAP_INTERVAL_MS 3000
#define AI_BACKEND_ESP_SR_AVAILABLE 0
#define AI_BACKEND_TFLM_AVAILABLE 0
#define AI_BACKEND_EDGE_IMPULSE_AVAILABLE 0

// ─── Global Objects & State ───────────────────────────────────────────────────
//
// HardwareSerial(1) selects UART1 - the second of the three hardware serial
// ports on the ESP32. UART0 is already wired to the USB chip and used for
// debug messages. If we used UART0 for the DFPlayer too, the USB output
// and the DFPlayer commands would collide and both would stop working.
HardwareSerial dfSerial(1);
DFRobotDFPlayerMini dfPlayer;

// Tracks whether the DFPlayer started up successfully. If it didn't respond
// during setup(), this stays false and we skip audio commands in the loop -
// so the sensor and console logging still work without the DFPlayer wired.
bool dfPlayerReady = false;

// Cached indexed file count on the SD card, reported by DFPlayer.
// This lets trigger playback pick from all available files automatically.
int sdIndexedTrackCount = 0;

// Cached file count for folder 01. Some DFPlayer clones report this reliably
// even when total indexed file count is unsupported or returns -1.
int folderOneTrackCount = 0;

// Cached file count for folder 02 (goodbye tracks).
int folderTwoTrackCount = 0;

// Active playback command style chosen from available file-count signals.
PlaybackMode playbackMode = PLAYBACK_NONE;

// Tracks the last runtime DFPlayer init attempt timestamp.
unsigned long lastDfPlayerInitAttemptTime = 0;

// Timestamp recorded the moment DFPlayer becomes ready.
// Used to schedule the post-startup catalog scan safely from loop().
unsigned long dfReadyTime = 0;

// Set to true once the post-startup catalog scan and self-test have run.
// Prevents the scan from firing more than once per boot.
bool startupCatalogDone = false;

// Used by SINGLE_SENSOR_INTENT_ALTERNATE mode to pick the next intent.
// Start at goodbye so the first resolved intent becomes greeting.
TriggerIntent lastTriggerIntent = TRIGGER_INTENT_GOODBYE;

// Deferred refresh state for SD card hot-plug events.
bool catalogRefreshPending = false;
unsigned long catalogRefreshRequestedAt = 0;

// Timestamp of the last DFPlayer event byte parsed from UART.
unsigned long lastDfPlayerEventTime = 0;

// AI bootstrap runtime state.
AiBackend aiSelectedBackend = AI_BACKEND_NONE;
AiHeuristicConfig aiBootstrapConfig = {0.08f};
unsigned long lastAiBootstrapTime = 0;
bool aiBootstrapPatternSpeech = false;

// Manual trigger cooldown timestamp (rollover-safe with unsigned subtraction).
unsigned long lastManualTriggerTime = 0;

#if WEB_CHAT_ENABLED
WebServer webServer(WEB_SERVER_PORT);
bool webServerReady = false;
#endif

// Non-blocking serial command line buffer.
char serialCommandBuffer[SERIAL_COMMAND_MAX_CHARS + 1] = {0};
size_t serialCommandLength = 0;
char chatResponseBuffer[CHAT_RESPONSE_MAX_CHARS + 1] = {0};

// Forward declaration so playRandomTrack can query DFPlayer feedback.
int printDfPlayerStatus();

// Forward declaration so trigger playback can refresh SD file catalog on demand.
int refreshTrackCatalog();

// Forward declaration for readable playback mode logging.
const char *playbackModeLabel();

// Forward declaration for readable intent logging.
const char *triggerIntentLabel(TriggerIntent intent);

// Forward declaration for deferred SD catalog refresh scheduling.
void scheduleDeferredCatalogRefresh(const char *reason);

// Forward declaration for startup diagnostics.
void runStartupPlaybackSelfTest();

// Forward declaration for DFPlayer init at boot and runtime retry.
bool tryInitializeDfPlayer(bool isRuntimeRetry);

// Forward declarations for manual serial command workflow.
void printConsoleHelp();
void printRuntimeStatus();
void handleSerialConsole();
void processConsoleCommandLine(const char *line);
void tryManualTrigger(ConsoleCommand command, const char *reason);
void playTrackForIntent(TriggerIntent triggerIntent);
void dispatchChatMessage(const char *inputText, ChatInputChannel channel, const char *sourceLabel);

#if LLM_RELAY_ENABLED
bool fetchLlmResponse(const char *inputText, char *outBuf, size_t outBufSize);
#endif

#if WEB_CHAT_ENABLED
void initWebChat();
void handleWebRoot();
void handleWebChat();
void handleWebNotFound();
#endif

// ─── Helper: Play a Random Track ──────────────────────────────────────────────
void playTrackForIntent(TriggerIntent triggerIntent)
{
  lastTriggerIntent = triggerIntent;

  int selectedFolder = folderForTriggerIntent(triggerIntent);
  int safeCount = trackCountForIntent(triggerIntent, folderOneTrackCount, folderTwoTrackCount);
  bool useIndexedFallback = false;

  // If selected intent folder is empty but indexed tracks are available,
  // keep playback alive as a fallback for mixed/legacy SD layouts.
  if (safeCount < 1 && sdIndexedTrackCount > 0)
  {
    useIndexedFallback = true;
    safeCount = sdIndexedTrackCount;
  }

  // If we don't know track count yet, query DFPlayer right before playback.
  if (safeCount < 1 && dfPlayerReady)
  {
    if (catalogRefreshPending)
    {
      Serial.println("[Chatbot] Catalog refresh pending after card event - skipping immediate SD query.");
    }
    else
    {
      Serial.println("[Doorbell] Track cache empty - querying SD now...");
      refreshTrackCatalog();
      safeCount = trackCountForIntent(triggerIntent, folderOneTrackCount, folderTwoTrackCount);
      useIndexedFallback = false;

      if (safeCount < 1 && sdIndexedTrackCount > 0)
      {
        useIndexedFallback = true;
        safeCount = sdIndexedTrackCount;
      }
    }

    if (safeCount < 1 && sdIndexedTrackCount > 0)
    {
      useIndexedFallback = true;
      safeCount = sdIndexedTrackCount;
    }
  }

  if (safeCount < 1)
  {
    Serial.print("[Doorbell] No playable files for intent ");
    Serial.print(triggerIntentLabel(triggerIntent));
    Serial.print(" (folder ");
    Serial.print(selectedFolder);
    Serial.println(") - playback skipped.");
    return;
  }

  // random(1, safeCount + 1) returns 1..safeCount inclusive.
  int randomCandidate = safeCount > 1 ? static_cast<int>(random(1, safeCount + 1)) : 1;
  int track = chooseTrackFromInclusiveRandom(safeCount, randomCandidate);

  Serial.print("[Doorbell] TRIGGERED - requesting random track ");
  Serial.print(track);
  Serial.print(" of ");
  Serial.print(safeCount);
  Serial.print(" | intent=");
  Serial.print(triggerIntentLabel(triggerIntent));
  Serial.print(" | folder=");
  Serial.print(selectedFolder);
  Serial.print(" via ");
  Serial.println(useIndexedFallback ? "play(track) indexed fallback" : "playFolder(intent, track)");

  // Only send the command to the DFPlayer if it actually initialised.
  // If the DFPlayer isn't wired yet, we just skip this and keep logging.
  if (dfPlayerReady)
  {
    if (useIndexedFallback)
    {
      Serial.println("[Doorbell] play(track)");
      dfPlayer.play(track);
    }
    else
    {
      Serial.print("[Doorbell] playFolder(");
      Serial.print(selectedFolder);
      Serial.print(", ");
      Serial.print(track);
      Serial.println(")");
      dfPlayer.playFolder(selectedFolder, track);
    }

    delay(250);
    printDfPlayerStatus();
  }
  else
  {
    Serial.println("[Doorbell] (DFPlayer not connected - audio skipped)");
  }
}

void playRandomTrack()
{
  TriggerIntent triggerIntent =
      nextIntentForSingleSensorMode(static_cast<SingleSensorIntentMode>(SINGLE_SENSOR_INTENT_MODE), lastTriggerIntent);

  playTrackForIntent(triggerIntent);
}

// ─── Helper: Playback Mode Label ─────────────────────────────────────────────
const char *playbackModeLabel()
{
  if (playbackMode == PLAYBACK_INDEXED)
  {
    return "play(track)";
  }
  if (playbackMode == PLAYBACK_FOLDER_01)
  {
    return "playFolder(intent, track)";
  }
  return "no playback mode";
}

const char *triggerIntentLabel(TriggerIntent intent)
{
  if (intent == TRIGGER_INTENT_GOODBYE)
  {
    return "goodbye";
  }
  return "greeting";
}

void scheduleDeferredCatalogRefresh(const char *reason)
{
  catalogRefreshPending = true;
  catalogRefreshRequestedAt = millis();

  Serial.print("[Doorbell] ");
  Serial.print(reason);
  Serial.print(" - deferring catalog refresh for ");
  Serial.print(CARD_EVENT_REFRESH_DELAY_MS);
  Serial.println("ms.");
}

// ─── Helper: Refresh Track Catalog ───────────────────────────────────────────
// DFPlayer clones differ: some support total indexed counts, others only
// report folder counts. This helper chooses the best available mode.
int refreshTrackCatalog()
{
  const int greetingFolder = folderForTriggerIntent(TRIGGER_INTENT_GREETING);
  const int goodbyeFolder = folderForTriggerIntent(TRIGGER_INTENT_GOODBYE);

  if (!dfPlayerReady)
  {
    sdIndexedTrackCount = 0;
    folderOneTrackCount = 0;
    folderTwoTrackCount = 0;
    playbackMode = PLAYBACK_NONE;
    return 0;
  }

  int indexedDetectedCount = dfPlayer.readFileCounts();
  int greetingDetectedCount = dfPlayer.readFileCountsInFolder(greetingFolder);
  int goodbyeDetectedCount = dfPlayer.readFileCountsInFolder(goodbyeFolder);

  sdIndexedTrackCount = indexedDetectedCount > 0 ? indexedDetectedCount : 0;
  folderOneTrackCount = greetingDetectedCount > 0 ? greetingDetectedCount : 0;
  folderTwoTrackCount = goodbyeDetectedCount > 0 ? goodbyeDetectedCount : 0;

  if (sdIndexedTrackCount > 0)
  {
    playbackMode = PLAYBACK_INDEXED;
  }
  else if (folderOneTrackCount > 0 || folderTwoTrackCount > 0)
  {
    playbackMode = PLAYBACK_FOLDER_01;
  }
  else
  {
    playbackMode = PLAYBACK_NONE;
  }

  if (sdIndexedTrackCount > 0)
  {
    Serial.print("[Doorbell] SD indexed file count detected: ");
    Serial.println(sdIndexedTrackCount);
  }

  Serial.print("[Doorbell] SD greeting folder file count detected: ");
  Serial.println(folderOneTrackCount);
  Serial.print("[Doorbell] SD goodbye folder file count detected: ");
  Serial.println(folderTwoTrackCount);

  if (playbackMode == PLAYBACK_INDEXED)
  {
    Serial.println("[Doorbell] Audio mode selected: play(track) with folder-based intent testing");
    return sdIndexedTrackCount;
  }

  if (playbackMode == PLAYBACK_FOLDER_01)
  {
    Serial.println("[Doorbell] Audio mode selected: playFolder(intent, track)");
    return folderOneTrackCount + folderTwoTrackCount;
  }

  if (indexedDetectedCount == 0 && greetingDetectedCount == 0 && goodbyeDetectedCount == 0)
  {
    Serial.println("[Doorbell] No playable files detected (indexed=0, greeting=0, goodbye=0).");
  }
  else
  {
    Serial.print("[Doorbell] File count read failed (indexed=");
    Serial.print(indexedDetectedCount);
    Serial.print(", greetingFolder=");
    Serial.print(greetingDetectedCount);
    Serial.print(", goodbyeFolder=");
    Serial.print(goodbyeDetectedCount);
    Serial.println(").");
  }

  return 0;
}

// ─── Helper: Print DFPlayer Status Events ────────────────────────────────────
// The DFPlayer can report card/file errors over UART. Printing those messages
// in plain language makes it obvious whether silence is caused by wiring,
// missing files, unsupported format, or the amp/speaker path.
int printDfPlayerStatus()
{
  if (!dfPlayerReady)
  {
    return 0;
  }

  int lastError = 0;

  while (dfPlayer.available())
  {
    lastDfPlayerEventTime = millis();

    uint8_t type = dfPlayer.readType();
    int value = dfPlayer.read();

    if (type == DFPlayerError)
    {
      lastError = value;
      Serial.print("[DFPlayer] Error code: ");
      Serial.println(value);
      Serial.println("  1=Busy  2=Sleeping  3=SerialWrongStack  4=CheckSumNotMatch");
      Serial.println("  5=FileIndexOut  6=FileMismatch  7=Advertise");
      if (value == 6)
      {
        Serial.println("  Cannot find requested file for the issued command path/index.");
      }
    }
    else if (type == DFPlayerCardOnline)
    {
      Serial.println("[DFPlayer] Card online.");
      scheduleDeferredCatalogRefresh("Card online event");
    }
    else if (type == DFPlayerCardInserted)
    {
      Serial.println("[DFPlayer] Card inserted.");
      scheduleDeferredCatalogRefresh("Card inserted event");
    }
    else if (type == DFPlayerCardRemoved)
    {
      Serial.println("[DFPlayer] Card removed.");
      sdIndexedTrackCount = 0;
      folderOneTrackCount = 0;
      folderTwoTrackCount = 0;
      playbackMode = PLAYBACK_NONE;
      catalogRefreshPending = false;
    }
    else if (type == DFPlayerPlayFinished)
    {
      Serial.print("[DFPlayer] Finished track: ");
      Serial.println(value);
    }
  }

  return lastError;
}

// ─── Helper: Startup Playback Self-Test ─────────────────────────────────────
// This diagnostic runs once at boot so we can identify which DFPlayer play
// command style works on the current card/module combination.
void runStartupPlaybackSelfTest()
{
  if (!dfPlayerReady)
  {
    return;
  }

  // These counters help us distinguish "card mounted but wrong path" from
  // "card content not visible at all".
  int totalFiles = refreshTrackCatalog();

  Serial.print("[Doorbell] SD indexed file count cache: ");
  Serial.println(sdIndexedTrackCount);
  Serial.print("[Doorbell] SD greeting folder file count cache: ");
  Serial.println(folderOneTrackCount);
  Serial.print("[Doorbell] SD goodbye folder file count cache: ");
  Serial.println(folderTwoTrackCount);
  Serial.print("[Doorbell] Audio mode selected at startup: ");
  Serial.println(playbackModeLabel());

  if (totalFiles > 0)
  {
    TriggerIntent startupIntent = nextIntentForSingleSensorMode(
        static_cast<SingleSensorIntentMode>(SINGLE_SENSOR_INTENT_MODE), TRIGGER_INTENT_GOODBYE);
    int startupFolder = folderForTriggerIntent(startupIntent);
    int startupCount = trackCountForIntent(startupIntent, folderOneTrackCount, folderTwoTrackCount);

    if (startupCount > 0)
    {
      Serial.print("[Doorbell] Startup self-test: playFolder(");
      Serial.print(startupFolder);
      Serial.print(",1) -> first ");
      Serial.print(triggerIntentLabel(startupIntent));
      Serial.println(" file");
      dfPlayer.playFolder(startupFolder, 1);
    }
    else if (playbackMode == PLAYBACK_INDEXED)
    {
      Serial.println("[Doorbell] Startup self-test: play(1) -> first indexed file on card");
      dfPlayer.play(1);
    }
    else
    {
      Serial.println("[Doorbell] Startup self-test skipped (selected intent folder empty).");
    }

    delay(1200);
    printDfPlayerStatus();
  }
  else
  {
    Serial.println("[Doorbell] Startup self-test skipped (no indexed files detected).");
  }
}

// ─── Helper: Initialize / Re-Initialize DFPlayer ───────────────────────────
// Returns true when DFPlayer is ready. Safe to call repeatedly.
bool tryInitializeDfPlayer(bool isRuntimeRetry)
{
  if (dfPlayerReady)
  {
    return true;
  }

  if (!dfPlayer.begin(dfSerial))
  {
    return false;
  }

  dfPlayerReady = true;
  dfPlayer.volume(VOLUME);
  dfReadyTime = millis();
  startupCatalogDone = false;
  catalogRefreshPending = false;
  lastDfPlayerEventTime = millis();

  if (isRuntimeRetry)
  {
    Serial.println("[Doorbell] DFPlayer ready after runtime retry.");
  }
  else
  {
    Serial.println("[Doorbell] DFPlayer ready.");
  }

  Serial.print("[Doorbell] DFPlayer volume set to ");
  Serial.println(VOLUME);
  Serial.println("[Doorbell] Audio mode: intent-based folder routing (01=greeting, 02=goodbye)");
  Serial.println("[Doorbell] Catalog scan scheduled - will run after DFPlayer settles.");

  // Do NOT query file counts or play anything here. The DFPlayer clone keeps
  // sending startup UART events for several seconds after begin() returns.
  // Sending query commands during that window garbles the serial state machine
  // and causes a crash or hung read. Instead, loop() will run the catalog scan
  // and self-test once the module has had 5 seconds to settle.
  return true;
}

void runAiBootstrapIfDue(unsigned long nowMs)
{
#if AI_BOOTSTRAP_ENABLED
  if (nowMs - lastAiBootstrapTime < AI_BOOTSTRAP_INTERVAL_MS)
  {
    return;
  }

  lastAiBootstrapTime = nowMs;

  AiSyntheticPattern pattern = aiBootstrapPatternSpeech ? AI_SYNTHETIC_SPEECH : AI_SYNTHETIC_SILENCE;
  aiBootstrapPatternSpeech = !aiBootstrapPatternSpeech;

  AiInferenceResult result = {false, 0.0f, "n/a", 0.0f};

  unsigned long inferenceStartUs = micros();
  AiStatus status = runBootstrapInference(pattern, aiBootstrapConfig, &result);
  unsigned long inferenceElapsedUs = micros() - inferenceStartUs;

  if (status != AI_STATUS_OK)
  {
    Serial.print("[AI] Bootstrap inference failed: status=");
    Serial.println((int)status);
    return;
  }

  Serial.print("[AI] backend=");
  Serial.print(backendLabel(aiSelectedBackend));
  Serial.print(" pattern=");
  Serial.print(pattern == AI_SYNTHETIC_SPEECH ? "speech" : "silence");
  Serial.print(" result=");
  Serial.print(result.label);
  Serial.print(" rms=");
  Serial.print(result.rms, 4);
  Serial.print(" conf=");
  Serial.print(result.confidence, 3);
  Serial.print(" latency_us=");
  Serial.println(inferenceElapsedUs);
#else
  (void)nowMs;
#endif
}

void dispatchChatMessage(const char *inputText, ChatInputChannel channel, const char *sourceLabel)
{
  Serial.print("[Chat][");
  Serial.print(sourceLabel);
  Serial.print("] user: ");
  Serial.println(inputText != nullptr ? inputText : "");

#if LLM_RELAY_ENABLED
  if (fetchLlmResponse(inputText, chatResponseBuffer, sizeof(chatResponseBuffer)))
  {
    Serial.print("[Chat][");
    Serial.print(sourceLabel);
    Serial.print("] bot (llm): ");
    Serial.println(chatResponseBuffer);
    return;
  }
  Serial.println("[LLM] Falling back to keyword responses.");
#endif

  ChatRequest request = {inputText, channel};
  ChatResponse responseMeta = {CHAT_INTENT_GENERAL, false};

  if (!generateChatResponse(request, chatResponseBuffer, sizeof(chatResponseBuffer), &responseMeta))
  {
    Serial.println("[Chatbot] Failed to generate response.");
    return;
  }

  Serial.print("[Chat][");
  Serial.print(sourceLabel);
  Serial.print("] bot: ");
  Serial.println(chatResponseBuffer);

  // TTS will be routed here when implemented: tts_speak(chatResponseBuffer)
  // shouldSpeak=true signals greeting/goodbye intents that should have audio.
}

#if LLM_RELAY_ENABLED
// Sends inputText to the configured LLM endpoint and writes the response into
// outBuf. Returns false if WiFi is not connected, endpoint is unconfigured, or
// the HTTP request fails. Caller falls back to keyword responses on false.
bool fetchLlmResponse(const char *inputText, char *outBuf, size_t outBufSize)
{
  if (WiFi.status() != WL_CONNECTED || strlen(LLM_ENDPOINT_URL) == 0)
  {
    return false;
  }

  // JSON-escape the input text to handle quotes and backslashes safely.
  char escaped[128] = {0};
  size_t j = 0;
  const char *src = inputText != nullptr ? inputText : "";
  while (*src != '\0' && j < sizeof(escaped) - 2)
  {
    if (*src == '"' || *src == '\\')
    {
      escaped[j++] = '\\';
    }
    escaped[j++] = *src++;
  }
  escaped[j] = '\0';

  char body[300] = {0};
  snprintf(body, sizeof(body),
           "{\"model\":\"%s\",\"messages\":[{\"role\":\"user\",\"content\":\"%s\"}],\"stream\":false,\"think\":false}",
           LLM_MODEL,
           escaped);

  HTTPClient http;
  http.begin(LLM_ENDPOINT_URL);
  http.addHeader("Content-Type", "application/json");
  if (strlen(LLM_API_KEY) > 0)
  {
    http.addHeader("Authorization", "Bearer " LLM_API_KEY);
  }
  http.setTimeout(8000);

  int code = http.POST(body);
  if (code != 200)
  {
    Serial.print("[LLM] Request failed: HTTP ");
    Serial.println(code);
    http.end();
    return false;
  }

  String raw = http.getString();
  http.end();

  // Extract the assistant content from OpenAI-compatible response JSON.
  // Targets the first "content":"<text>" field in the response body.
  const char *marker = "\"content\":\"";
  int pos = raw.indexOf(marker);
  if (pos < 0)
  {
    return false;
  }

  const char *cursor = raw.c_str() + pos + strlen(marker);
  size_t i = 0;
  while (*cursor != '\0' && i < outBufSize - 1)
  {
    if (*cursor == '\\' && *(cursor + 1) != '\0')
    {
      char next = *(cursor + 1);
      if (next == '"' || next == '\\')
      {
        outBuf[i++] = next;
        cursor += 2;
        continue;
      }
      if (next == 'n')
      {
        outBuf[i++] = ' '; // flatten newlines for serial/web display
        cursor += 2;
        continue;
      }
    }
    if (*cursor == '"')
    {
      break;
    }
    outBuf[i++] = *cursor++;
  }
  outBuf[i] = '\0';
  return i > 0;
}
#endif

#if WEB_CHAT_ENABLED
void handleWebRoot()
{
  static const char page[] =
      "<!doctype html><html><head><meta charset='utf-8'>"
      "<meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>Tiny Physical Chatbot</title>"
      "<style>body{font-family:Segoe UI,Arial,sans-serif;margin:24px;background:#f2f4f7;}"
      "h1{margin:0 0 12px 0;}#log{background:#fff;border:1px solid #ccd3dd;border-radius:8px;padding:12px;height:280px;overflow:auto;}"
      "form{display:flex;gap:8px;margin-top:12px;}input{flex:1;padding:10px;}button{padding:10px 14px;}"
      ".u{color:#0b4f8a}.b{color:#145c2e}</style></head><body>"
      "<h1>Tiny Physical Chatbot</h1><p>Send text to the ESP32 AI pipeline.</p>"
      "<div id='log'></div><form id='f'><input id='m' placeholder='Type message'><button>Send</button></form>"
      "<script>const log=document.getElementById('log');const f=document.getElementById('f');const m=document.getElementById('m');"
      "function add(c,t){const d=document.createElement('div');d.className=c;d.textContent=t;log.appendChild(d);log.scrollTop=log.scrollHeight;}"
      "f.onsubmit=async(e)=>{e.preventDefault();const text=m.value.trim();if(!text)return;add('u','You: '+text);m.value='';"
      "const r=await fetch('/chat',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'text='+encodeURIComponent(text)});"
      "const reply=await r.text();add('b','Bot: '+reply);};</script></body></html>";

  webServer.send(200, "text/html", page);
}

void handleWebChat()
{
  String text = webServer.arg("text");
  if (text.length() == 0)
  {
    webServer.send(400, "text/plain", "Missing text field.");
    return;
  }

  dispatchChatMessage(text.c_str(), CHAT_INPUT_WEB, "web");
  webServer.send(200, "text/plain", chatResponseBuffer);
}

void handleWebNotFound()
{
  webServer.send(404, "text/plain", "Not found");
}

void initWebChat()
{
  if (strlen(WIFI_STA_SSID) > 0)
  {
    WiFi.mode(WIFI_AP_STA);
  }
  else
  {
    WiFi.mode(WIFI_AP);
  }

  bool apOk = WiFi.softAP(WEB_AP_SSID, WEB_AP_PASSWORD);
  if (!apOk)
  {
    Serial.println("[Web] Failed to start AP mode; web chat disabled.");
    webServerReady = false;
    return;
  }

  if (strlen(WIFI_STA_SSID) > 0)
  {
    Serial.print("[Web] Connecting to WiFi: ");
    Serial.println(WIFI_STA_SSID);
    WiFi.begin(WIFI_STA_SSID, WIFI_STA_PASSWORD);
    unsigned long staStart = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - staStart < 10000)
    {
      delay(250);
    }
    if (WiFi.status() == WL_CONNECTED)
    {
      Serial.print("[Web] STA connected, IP: ");
      Serial.println(WiFi.localIP());
    }
    else
    {
      Serial.println("[Web] STA connection timed out - AP-only mode.");
    }
  }

  webServer.on("/", HTTP_GET, handleWebRoot);
  webServer.on("/chat", HTTP_POST, handleWebChat);
  webServer.onNotFound(handleWebNotFound);
  webServer.begin();
  webServerReady = true;

  Serial.print("[Web] AP ready: ssid=");
  Serial.println(WEB_AP_SSID);
  Serial.print("[Web] Open http://");
  Serial.println(WiFi.softAPIP());
}
#endif

void printConsoleHelp()
{
  Serial.println("[Chatbot] Commands: help | status | chat <text>");
  Serial.println("[Chatbot]   (Audio: play | greet | goodbye | refresh  -- requires DFPlayer)");
}

void printRuntimeStatus()
{
  Serial.print("[Chatbot] Status: dfReady=");
  Serial.print(dfPlayerReady ? "yes" : "no");
  Serial.print(" mode=");
  Serial.print(playbackModeLabel());
  Serial.print(" tracks(indexed=");
  Serial.print(sdIndexedTrackCount);
  Serial.print(", greeting=");
  Serial.print(folderOneTrackCount);
  Serial.print(", goodbye=");
  Serial.print(folderTwoTrackCount);
  Serial.print(") refreshPending=");
  Serial.print(catalogRefreshPending ? "yes" : "no");
#if WEB_CHAT_ENABLED
  Serial.print(" web=");
  Serial.println(webServerReady ? "up" : "down");
#else
  Serial.println(" web=disabled");
#endif
}

void tryManualTrigger(ConsoleCommand command, const char *reason)
{
  unsigned long nowMs = millis();
  if (isDebounceActive(nowMs, lastManualTriggerTime, MANUAL_TRIGGER_COOLDOWN_MS))
  {
    unsigned long waitMs = MANUAL_TRIGGER_COOLDOWN_MS - (nowMs - lastManualTriggerTime);
    Serial.print("[Chatbot] Ignored '");
    Serial.print(reason);
    Serial.print("' during cooldown. Retry in ");
    Serial.print(waitMs);
    Serial.println("ms.");
    return;
  }

  lastManualTriggerTime = nowMs;
  Serial.print("[Chatbot] Manual command accepted: ");
  Serial.println(reason);

  if (command == CONSOLE_COMMAND_GREET)
  {
    playTrackForIntent(TRIGGER_INTENT_GREETING);
    return;
  }

  if (command == CONSOLE_COMMAND_GOODBYE)
  {
    playTrackForIntent(TRIGGER_INTENT_GOODBYE);
    return;
  }

  playRandomTrack();
}

void processConsoleCommandLine(const char *line)
{
  if (line != nullptr)
  {
    const char *chatPrefix = "chat ";
    size_t prefixLen = 5;
    bool hasPrefix = true;
    for (size_t i = 0; i < prefixLen; ++i)
    {
      char a = line[i];
      if (a == '\0')
      {
        hasPrefix = false;
        break;
      }

      if (a >= 'A' && a <= 'Z')
      {
        a = static_cast<char>(a - 'A' + 'a');
      }

      if (a != chatPrefix[i])
      {
        hasPrefix = false;
        break;
      }
    }

    if (hasPrefix)
    {
      const char *message = line + prefixLen;
      dispatchChatMessage(message, CHAT_INPUT_SERIAL, "serial");
      return;
    }
  }

  ConsoleCommand command = parseConsoleCommand(line);
  if (command == CONSOLE_COMMAND_NONE)
  {
    Serial.print("[Chatbot] Unknown command: '");
    Serial.print(line != nullptr ? line : "");
    Serial.println("'. Type 'help'.");
    return;
  }

  if (command == CONSOLE_COMMAND_HELP)
  {
    printConsoleHelp();
    return;
  }

  if (command == CONSOLE_COMMAND_STATUS)
  {
    printRuntimeStatus();
    return;
  }

  if (command == CONSOLE_COMMAND_PLAY)
  {
    tryManualTrigger(command, "play");
    return;
  }

  if (command == CONSOLE_COMMAND_GREET)
  {
    tryManualTrigger(command, "greet");
    return;
  }

  if (command == CONSOLE_COMMAND_GOODBYE)
  {
    tryManualTrigger(command, "goodbye");
    return;
  }

  if (command == CONSOLE_COMMAND_REFRESH)
  {
    if (!dfPlayerReady)
    {
      Serial.println("[Doorbell] Refresh skipped: DFPlayer not ready.");
      return;
    }

    if (catalogRefreshPending)
    {
      Serial.println("[Doorbell] Refresh skipped: deferred card refresh already pending.");
      return;
    }

    Serial.println("[Doorbell] Running on-demand catalog refresh...");
    refreshTrackCatalog();
    return;
  }
}

void handleSerialConsole()
{
  while (Serial.available() > 0)
  {
    char c = static_cast<char>(Serial.read());
    if (c == '\r')
    {
      continue;
    }

    if (c == '\n')
    {
      serialCommandBuffer[serialCommandLength] = '\0';
      if (serialCommandLength > 0)
      {
        processConsoleCommandLine(serialCommandBuffer);
      }
      serialCommandLength = 0;
      serialCommandBuffer[0] = '\0';
      continue;
    }

    if (serialCommandLength < SERIAL_COMMAND_MAX_CHARS)
    {
      serialCommandBuffer[serialCommandLength++] = c;
    }
    else
    {
      serialCommandBuffer[0] = '\0';
      serialCommandLength = 0;
      Serial.println("[Chatbot] Command too long. Type 'help' for valid commands.");
    }
  }
}

// ─── setup() - Runs Once on Power-On ─────────────────────────────────────────
void setup()
{

  Serial.begin(115200);
  Serial.println("[Chatbot] Starting up...");

  // Try to connect to the DFPlayer. We give it a moment to power up first
  // because it needs to read the SD card directory on startup, which takes
  // a short time after VCC is applied.
  dfSerial.begin(9600, SERIAL_8N1, 16, 17);
  delay(500);

  // Some DFPlayer boards are slow to boot and won't answer on the first UART
  // handshake right after power-up. I retry a few times so a brief startup
  // delay doesn't look like a wiring fault.
  bool dfStarted = false;
  for (int attempt = 1; attempt <= 5; attempt++)
  {
    if (tryInitializeDfPlayer(false))
    {
      dfStarted = true;
      break;
    }
    Serial.print("[Doorbell] DFPlayer init retry ");
    Serial.print(attempt);
    Serial.println("/5...");
    delay(400);
  }

  if (!dfStarted)
  {
    // Not fatal in this test build - we log a warning and continue.
    // Sensor detection and console logging will still work.
    Serial.println("[WARNING] DFPlayer not responding - audio disabled.");
    Serial.println("  Check: 5V on DFPlayer VCC, wiring on GPIO16/17,");
    Serial.println("  and 1k ohm resistor on DFPlayer RX pin.");
    Serial.print("[Chatbot] Will keep retrying DFPlayer init every ");
    Serial.print(DFPLAYER_RETRY_MS / 1000);
    Serial.println(" seconds while running.");

    // Avoid immediate repeated retries right after setup.
    lastDfPlayerInitAttemptTime = millis();
  }

  // Seed the random number generator using hardware electrical noise from
  // the ESP32's radio circuitry. Without this, random() would produce the
  // same sequence of numbers every single time the board restarts.
  randomSeed(esp_random());

  // Select an AI backend placeholder and enable bootstrap telemetry.
  aiSelectedBackend = chooseBackend(
      AI_BACKEND_ESP_SR,
      AI_BACKEND_ESP_SR_AVAILABLE,
      AI_BACKEND_TFLM_AVAILABLE,
      AI_BACKEND_EDGE_IMPULSE_AVAILABLE,
      0u);

  Serial.print("[AI] Bootstrap enabled: ");
  Serial.println(AI_BOOTSTRAP_ENABLED ? "yes" : "no");
  Serial.print("[AI] Selected backend: ");
  Serial.println(backendLabel(aiSelectedBackend));
  Serial.println("[AI] Running synthetic inference every 3000ms until hardware audio is integrated.");

#if WEB_CHAT_ENABLED
  initWebChat();
#endif

  Serial.println("[Chatbot] Ready.");
  printConsoleHelp();
  Serial.println("[Chatbot] Enter 'chat <text>' to start a conversation.");

  runAiBootstrapIfDue(millis());
}

// ─── loop() - Runs Repeatedly Forever ────────────────────────────────────────
void loop()
{

  // If DFPlayer missed setup init, keep retrying in the background.
  // This avoids needing a serial-monitor reconnect/reset for recovery.
  if (!dfPlayerReady && millis() - lastDfPlayerInitAttemptTime >= DFPLAYER_RETRY_MS)
  {
    lastDfPlayerInitAttemptTime = millis();
    tryInitializeDfPlayer(true);
  }

  // Run catalog scan + startup self-test once, 5 seconds after DFPlayer becomes
  // ready. This delay lets the clone finish sending its own startup events so
  // the readFileCounts() queries go out over a clean, idle UART line.
  if (shouldRunStartupCatalogScan(dfPlayerReady, startupCatalogDone, millis(), dfReadyTime, 5000))
  {
    startupCatalogDone = true;
    Serial.println("[Doorbell] DFPlayer settled - running startup catalog scan.");
    runStartupPlaybackSelfTest();
  }

  // Poll DFPlayer feedback continuously so card/file errors are visible
  // immediately instead of failing silently.
  printDfPlayerStatus();

  // If we recently saw card insert/online events, wait until DFPlayer has had
  // enough time to re-index and UART traffic is quiet before querying counts.
  if (dfPlayerReady && catalogRefreshPending)
  {
    unsigned long nowForCatalog = millis();
    bool minDelayElapsed = (nowForCatalog - catalogRefreshRequestedAt) >= CARD_EVENT_REFRESH_DELAY_MS;
    bool uartQuiet = (nowForCatalog - lastDfPlayerEventTime) >= CARD_EVENT_UART_QUIET_MS;

    if (minDelayElapsed && uartQuiet)
    {
      catalogRefreshPending = false;
      Serial.println("[Doorbell] Running deferred catalog refresh after card event...");
      int refreshedCount = refreshTrackCatalog();
      if (refreshedCount < 1)
      {
        Serial.println("[Doorbell] Deferred refresh found no playable files yet.");
      }
    }
  }

#if WEB_CHAT_ENABLED
  if (webServerReady)
  {
    webServer.handleClient();
  }
#endif

  handleSerialConsole();

  unsigned long nowMs = millis();
  runAiBootstrapIfDue(nowMs);
}
