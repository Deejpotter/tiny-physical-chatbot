#ifndef CHATBOT_LOGIC_H
#define CHATBOT_LOGIC_H

#include <stddef.h>

enum ChatInputChannel
{
  CHAT_INPUT_SERIAL = 0,
  CHAT_INPUT_WEB,
  CHAT_INPUT_MIC_STT
};

enum ChatResponseIntent
{
  CHAT_INTENT_GENERAL = 0,
  CHAT_INTENT_GREETING,
  CHAT_INTENT_GOODBYE,
  CHAT_INTENT_STATUS
};

struct ChatRequest
{
  const char *text;
  ChatInputChannel channel;
};

struct ChatResponse
{
  ChatResponseIntent intent;
  bool shouldSpeak;
};

// Generates a deterministic text response and lightweight intent for routing.
// Returns false if arguments are invalid or output buffer is too small.
bool generateChatResponse(const ChatRequest &request,
                          char *outText,
                          size_t outTextSize,
                          ChatResponse *outMeta);

// Returns a short human-readable label for logs/diagnostics.
const char *chatIntentLabel(ChatResponseIntent intent);

#endif
