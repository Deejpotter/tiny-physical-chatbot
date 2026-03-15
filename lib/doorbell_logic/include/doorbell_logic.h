#ifndef DOORBELL_LOGIC_H
#define DOORBELL_LOGIC_H

// Shared decision logic for playback selection and motion trigger guards.
// Keep this file free of Arduino/serial dependencies so tests can run natively.

enum PlaybackMode
{
  PLAYBACK_NONE = 0,
  PLAYBACK_INDEXED,
  PLAYBACK_FOLDER_01
};

enum TriggerIntent
{
  TRIGGER_INTENT_GREETING = 0,
  TRIGGER_INTENT_GOODBYE
};

enum SingleSensorIntentMode
{
  SINGLE_SENSOR_INTENT_GREETING_ONLY = 0,
  SINGLE_SENSOR_INTENT_GOODBYE_ONLY,
  SINGLE_SENSOR_INTENT_ALTERNATE
};

enum AudioFolderId
{
  AUDIO_FOLDER_GREETING = 1,
  AUDIO_FOLDER_GOODBYE = 2
};

enum ConsoleCommand
{
  CONSOLE_COMMAND_NONE = 0,
  CONSOLE_COMMAND_HELP,
  CONSOLE_COMMAND_STATUS,
  CONSOLE_COMMAND_PLAY,
  CONSOLE_COMMAND_GREET,
  CONSOLE_COMMAND_GOODBYE,
  CONSOLE_COMMAND_REFRESH
};

struct CatalogDecision
{
  int indexedTrackCount;
  int folderTrackCount;
  PlaybackMode playbackMode;
  int activeTrackCount;
};

// Converts raw DFPlayer counts into normalized counts and chooses mode.
CatalogDecision decideCatalog(int indexedDetectedCount, int folderDetectedCount);

// Returns active track count for the selected mode using already-normalized counts.
int activeTrackCountForMode(PlaybackMode mode, int indexedTrackCount, int folderTrackCount);

// Clamps a random inclusive track number to a safe 1..N range for selected count.
// Returns 0 when no playable tracks are available.
int chooseTrackFromInclusiveRandom(int activeTrackCount, int randomInclusiveTrack);

// Maps trigger intent to the DFPlayer folder ID.
int folderForTriggerIntent(TriggerIntent intent);

// Resolves trigger intent for a single-sensor test mode.
TriggerIntent nextIntentForSingleSensorMode(SingleSensorIntentMode mode, TriggerIntent lastIntent);

// Returns the track count for the selected trigger intent.
int trackCountForIntent(TriggerIntent intent, int greetingTrackCount, int goodbyeTrackCount);

// Warm-up guard helper.
bool isInWarmup(unsigned long nowMs, unsigned long warmupMs);

// Debounce guard helper (rollover-safe due to unsigned subtraction).
bool isDebounceActive(unsigned long nowMs, unsigned long lastEventTimeMs, unsigned long debounceMs);

// Combined trigger decision used by loop() trigger gate.
bool shouldTriggerMotionPlayback(bool sensorIsHigh,
                                 unsigned long nowMs,
                                 unsigned long warmupMs,
                                 unsigned long lastEventTimeMs,
                                 unsigned long debounceMs);

// Startup catalog-scan scheduling helper.
bool shouldRunStartupCatalogScan(bool dfPlayerReady,
                                 bool startupCatalogDone,
                                 unsigned long nowMs,
                                 unsigned long dfReadyTimeMs,
                                 unsigned long settleDelayMs);

// Parses a USB serial command line into a normalized command value.
// Accepts case-insensitive tokens and ignores surrounding whitespace.
ConsoleCommand parseConsoleCommand(const char *line);

#endif
