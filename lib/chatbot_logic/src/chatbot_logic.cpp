#include "chatbot_logic.h"

#include <cctype>
#include <cstring>

namespace
{
constexpr size_t kScratchMax = 120;

void toLowerTrimmed(const char *input, char *output, size_t outputSize)
{
  if (input == nullptr || output == nullptr || outputSize < 2)
  {
    return;
  }

  const char *start = input;
  while (*start != '\0' && std::isspace(static_cast<unsigned char>(*start)))
  {
    start++;
  }

  const char *end = start + std::strlen(start);
  while (end > start && std::isspace(static_cast<unsigned char>(*(end - 1))))
  {
    end--;
  }

  size_t index = 0;
  for (const char *cursor = start; cursor < end && index < outputSize - 1; ++cursor)
  {
    output[index++] = static_cast<char>(std::tolower(static_cast<unsigned char>(*cursor)));
  }

  output[index] = '\0';
}

bool contains(const char *haystack, const char *needle)
{
  if (haystack == nullptr || needle == nullptr)
  {
    return false;
  }
  return std::strstr(haystack, needle) != nullptr;
}

// Returns true only if needle appears at a word boundary in haystack.
// Prevents short words like "hi" from matching inside words like "something".
bool containsWord(const char *haystack, const char *needle)
{
  if (haystack == nullptr || needle == nullptr)
  {
    return false;
  }
  const char *pos = haystack;
  const size_t needleLen = std::strlen(needle);
  while ((pos = std::strstr(pos, needle)) != nullptr)
  {
    bool startOk = (pos == haystack) || !std::isalpha(static_cast<unsigned char>(*(pos - 1)));
    bool endOk = !std::isalpha(static_cast<unsigned char>(*(pos + needleLen)));
    if (startOk && endOk)
    {
      return true;
    }
    pos++;
  }
  return false;
}

bool writeResponse(const char *text, char *outText, size_t outTextSize)
{
  if (text == nullptr || outText == nullptr || outTextSize < 2)
  {
    return false;
  }

  size_t len = std::strlen(text);
  if (len + 1 > outTextSize)
  {
    return false;
  }

  std::memcpy(outText, text, len + 1);
  return true;
}
} // namespace

const char *chatIntentLabel(ChatResponseIntent intent)
{
  if (intent == CHAT_INTENT_GREETING)
  {
    return "greeting";
  }
  if (intent == CHAT_INTENT_GOODBYE)
  {
    return "goodbye";
  }
  if (intent == CHAT_INTENT_STATUS)
  {
    return "status";
  }
  return "general";
}

bool generateChatResponse(const ChatRequest &request,
                          char *outText,
                          size_t outTextSize,
                          ChatResponse *outMeta)
{
  if (outText == nullptr || outMeta == nullptr || outTextSize < 2)
  {
    return false;
  }

  // Default meta - only greeting and goodbye override these.
  outMeta->intent = CHAT_INTENT_GENERAL;
  outMeta->shouldSpeak = false;

  char normalized[kScratchMax] = {0};
  toLowerTrimmed(request.text, normalized, sizeof(normalized));

  if (normalized[0] == '\0')
  {
    return writeResponse("Nothing received. Send a message or ask what I can do.", outText, outTextSize);
  }

  // Greeting — use word-boundary check for "hi"/"hey" to avoid false
  // matches inside words like "this", "something", "they".
  if (contains(normalized, "hello") || containsWord(normalized, "hi") ||
      containsWord(normalized, "hey") || contains(normalized, "howdy") ||
      contains(normalized, "greetings"))
  {
    outMeta->intent = CHAT_INTENT_GREETING;
    outMeta->shouldSpeak = true;
    return writeResponse("Hi! I'm Tiny Chatbot on ESP32. Chat via serial or this web UI. "
                         "Microphone STT and TTS voice output are next on the roadmap.",
                         outText,
                         outTextSize);
  }

  // Goodbye
  if (containsWord(normalized, "bye") || contains(normalized, "goodbye") ||
      contains(normalized, "see you") || contains(normalized, "farewell"))
  {
    outMeta->intent = CHAT_INTENT_GOODBYE;
    outMeta->shouldSpeak = true;
    return writeResponse("Goodbye! Come back when you're ready to keep building.", outText, outTextSize);
  }

  // System status
  if (containsWord(normalized, "status") || contains(normalized, "health") ||
      contains(normalized, "are you running") || contains(normalized, "still alive"))
  {
    outMeta->intent = CHAT_INTENT_STATUS;
    return writeResponse("ESP32 @ 240MHz. AI bootstrap cycling every 3s. "
                         "Serial + web chat online. Mic and TTS not yet wired.",
                         outText,
                         outTextSize);
  }

  // Capabilities / help
  if (contains(normalized, "what can you") || contains(normalized, "what do you") ||
      contains(normalized, "capabilities") || contains(normalized, "commands") ||
      containsWord(normalized, "help"))
  {
    return writeResponse("I can: chat over serial or web, run AI inference bootstrap, "
                         "and report system status. Next: microphone STT input + TTS voice output.",
                         outText,
                         outTextSize);
  }

  // Who / name
  if (contains(normalized, "who are you") || contains(normalized, "your name") ||
      contains(normalized, "what are you") || contains(normalized, "introduce"))
  {
    return writeResponse("I'm Tiny Chatbot - an ESP32-based AI assistant. "
                         "Connect to WiFi 'TinyChatbot-ESP32' and open http://192.168.4.1 to chat.",
                         outText,
                         outTextSize);
  }

  // How are you
  if (contains(normalized, "how are you") || contains(normalized, "how r you") ||
      contains(normalized, "how do you feel") || contains(normalized, "doing well"))
  {
    return writeResponse("Running well. CPU is cool, SRAM is mostly free, "
                         "and the AI bootstrap is cycling happily.",
                         outText,
                         outTextSize);
  }

  // Microphone / STT / voice input
  if (containsWord(normalized, "mic") || contains(normalized, "microphone") ||
      containsWord(normalized, "stt") || contains(normalized, "voice input") ||
      contains(normalized, "speech to text"))
  {
    return writeResponse("Microphone is Phase 2: INMP441 via I2S, captured into a ring buffer, "
                         "then STT feeds text into this same chat pipeline.",
                         outText,
                         outTextSize);
  }

  // TTS / speaker / voice output
  if (containsWord(normalized, "tts") || contains(normalized, "text to speech") ||
      contains(normalized, "speaker") || contains(normalized, "voice output") ||
      contains(normalized, "speak out"))
  {
    return writeResponse("TTS will stream through an I2S audio codec. "
                         "For now I respond in text only via serial and web.",
                         outText,
                         outTextSize);
  }

  // WiFi / network / web
  if (contains(normalized, "wifi") || contains(normalized, "network") ||
      contains(normalized, "websocket") || contains(normalized, "http") ||
      contains(normalized, "connect"))
  {
    return writeResponse("Running HTTP chat at 192.168.4.1 in AP mode. "
                         "Configure WIFI_STA_SSID in firmware to join your network for LLM relay.",
                         outText,
                         outTextSize);
  }

  // AI / LLM / model
  if (containsWord(normalized, "ai") || contains(normalized, "llm") ||
      contains(normalized, "machine learning") || contains(normalized, "neural") ||
      contains(normalized, "model") || contains(normalized, "smart") ||
      contains(normalized, "intelligence"))
  {
    return writeResponse("AI bootstrap is active (synthetic speech/silence inference). "
                         "Full LLM relay via WiFi API is ready to enable - set LLM_RELAY_ENABLED=1 and configure your endpoint.",
                         outText,
                         outTextSize);
  }

  // Memory
  if (contains(normalized, "memory") || contains(normalized, "psram") ||
      containsWord(normalized, "ram"))
  {
    return writeResponse("320KB SRAM + 4MB PSRAM. PSRAM is reserved for future model weights "
                         "(quantized LLM or TTS). Currently using ~14% of SRAM.",
                         outText,
                         outTextSize);
  }

  // Tell me something / fun fact
  if (contains(normalized, "tell me") || contains(normalized, "something interesting") ||
      contains(normalized, "fun fact") || containsWord(normalized, "fact"))
  {
    return writeResponse("Fun fact: the ESP32 has dual Xtensa LX6 cores at 240MHz + 4MB PSRAM "
                         "- enough for lightweight on-device AI inference.",
                         outText,
                         outTextSize);
  }

  // Joke
  if (contains(normalized, "joke") || contains(normalized, "funny") ||
      contains(normalized, "laugh") || contains(normalized, "humor"))
  {
    return writeResponse("Why did the ESP32 go to therapy? "
                         "Too many interrupt handlers and it couldn't process its feelings.",
                         outText,
                         outTextSize);
  }

  // Default fallback - no channel-specific canned text
  return writeResponse("I'm not sure what you mean. Try asking what I can do, "
                       "say hello, or ask about the AI pipeline.",
                       outText,
                       outTextSize);
}
