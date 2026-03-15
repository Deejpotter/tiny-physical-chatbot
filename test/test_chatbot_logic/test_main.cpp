#include <unity.h>

#include "chatbot_logic.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_generate_chat_response_handles_invalid_args(void)
{
  ChatRequest request = {"hello", CHAT_INPUT_SERIAL};
  ChatResponse meta = {CHAT_INTENT_GENERAL, false};
  char buffer[16] = {0};

  TEST_ASSERT_FALSE(generateChatResponse(request, nullptr, sizeof(buffer), &meta));
  TEST_ASSERT_FALSE(generateChatResponse(request, buffer, sizeof(buffer), nullptr));
  TEST_ASSERT_FALSE(generateChatResponse(request, buffer, 1, &meta));
}

void test_generate_chat_response_greeting_sets_speaking_intent(void)
{
  ChatRequest request = {" Hello ", CHAT_INPUT_SERIAL};
  ChatResponse meta = {CHAT_INTENT_GENERAL, false};
  char buffer[192] = {0};

  TEST_ASSERT_TRUE(generateChatResponse(request, buffer, sizeof(buffer), &meta));
  TEST_ASSERT_EQUAL_INT(CHAT_INTENT_GREETING, meta.intent);
  TEST_ASSERT_TRUE(meta.shouldSpeak);
}

void test_generate_chat_response_goodbye_sets_goodbye_intent(void)
{
  ChatRequest request = {"goodbye", CHAT_INPUT_WEB};
  ChatResponse meta = {CHAT_INTENT_GENERAL, false};
  char buffer[192] = {0};

  TEST_ASSERT_TRUE(generateChatResponse(request, buffer, sizeof(buffer), &meta));
  TEST_ASSERT_EQUAL_INT(CHAT_INTENT_GOODBYE, meta.intent);
  TEST_ASSERT_TRUE(meta.shouldSpeak);
}

void test_generate_chat_response_status_is_non_speaking(void)
{
  ChatRequest request = {"status", CHAT_INPUT_SERIAL};
  ChatResponse meta = {CHAT_INTENT_GENERAL, false};
  char buffer[192] = {0};

  TEST_ASSERT_TRUE(generateChatResponse(request, buffer, sizeof(buffer), &meta));
  TEST_ASSERT_EQUAL_INT(CHAT_INTENT_STATUS, meta.intent);
  TEST_ASSERT_FALSE(meta.shouldSpeak);
}

void test_generate_chat_response_empty_input_returns_prompt(void)
{
  ChatRequest request = {"   ", CHAT_INPUT_SERIAL};
  ChatResponse meta = {CHAT_INTENT_GENERAL, false};
  char buffer[192] = {0};

  TEST_ASSERT_TRUE(generateChatResponse(request, buffer, sizeof(buffer), &meta));
  TEST_ASSERT_EQUAL_INT(CHAT_INTENT_GENERAL, meta.intent);
  TEST_ASSERT_FALSE(meta.shouldSpeak);
}

void test_chat_intent_label(void)
{
  TEST_ASSERT_EQUAL_STRING("general", chatIntentLabel(CHAT_INTENT_GENERAL));
  TEST_ASSERT_EQUAL_STRING("greeting", chatIntentLabel(CHAT_INTENT_GREETING));
  TEST_ASSERT_EQUAL_STRING("goodbye", chatIntentLabel(CHAT_INTENT_GOODBYE));
  TEST_ASSERT_EQUAL_STRING("status", chatIntentLabel(CHAT_INTENT_STATUS));
}

int main(void)
{
  UNITY_BEGIN();

  RUN_TEST(test_generate_chat_response_handles_invalid_args);
  RUN_TEST(test_generate_chat_response_greeting_sets_speaking_intent);
  RUN_TEST(test_generate_chat_response_goodbye_sets_goodbye_intent);
  RUN_TEST(test_generate_chat_response_status_is_non_speaking);
  RUN_TEST(test_generate_chat_response_empty_input_returns_prompt);
  RUN_TEST(test_chat_intent_label);

  return UNITY_END();
}
