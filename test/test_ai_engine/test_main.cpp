#include <unity.h>

#include "ai_engine.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_backend_label_values(void)
{
  TEST_ASSERT_EQUAL_STRING("ESP-SR", backendLabel(AI_BACKEND_ESP_SR));
  TEST_ASSERT_EQUAL_STRING("TFLM", backendLabel(AI_BACKEND_TFLM));
  TEST_ASSERT_EQUAL_STRING("Edge Impulse", backendLabel(AI_BACKEND_EDGE_IMPULSE));
  TEST_ASSERT_EQUAL_STRING("None", backendLabel(AI_BACKEND_NONE));
}

void test_choose_backend_respects_preference_when_available(void)
{
  AiBackend selected = chooseBackend(AI_BACKEND_TFLM, true, true, true, 2u * 1024u * 1024u);
  TEST_ASSERT_EQUAL_INT(AI_BACKEND_TFLM, selected);
}

void test_choose_backend_falls_back_by_priority_and_memory(void)
{
  // ESP-SR unavailable due to low PSRAM, should fall back to TFLM.
  AiBackend selected = chooseBackend(AI_BACKEND_ESP_SR, true, true, true, 700u * 1024u);
  TEST_ASSERT_EQUAL_INT(AI_BACKEND_TFLM, selected);

  // If TFLM also memory-constrained, should use Edge Impulse when available.
  selected = chooseBackend(AI_BACKEND_TFLM, false, true, true, 200u * 1024u);
  TEST_ASSERT_EQUAL_INT(AI_BACKEND_EDGE_IMPULSE, selected);
}

void test_choose_backend_returns_none_when_nothing_available(void)
{
  AiBackend selected = chooseBackend(AI_BACKEND_NONE, false, false, false, 0u);
  TEST_ASSERT_EQUAL_INT(AI_BACKEND_NONE, selected);
}

void test_compute_rms_pcm16(void)
{
  const int16_t silence[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, computeRmsPcm16(silence, 8));

  const int16_t tone[4] = {16384, -16384, 16384, -16384};
  TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.5f, computeRmsPcm16(tone, 4));
}

void test_run_speech_heuristic_detects_speech(void)
{
  const int16_t samples[8] = {12000, -11000, 14000, -13000, 12500, -11500, 10000, -9000};
  AudioWindow window = {samples, 8, 16000};
  AiHeuristicConfig cfg = {0.10f};
  AiInferenceResult result = {false, 0.0f, 0, 0.0f};

  AiStatus status = runSpeechHeuristic(window, cfg, &result);

  TEST_ASSERT_EQUAL_INT(AI_STATUS_OK, status);
  TEST_ASSERT_TRUE(result.speechDetected);
  TEST_ASSERT_EQUAL_STRING("speech", result.label);
  TEST_ASSERT_TRUE(result.rms >= 0.10f);
}

void test_run_speech_heuristic_handles_no_data(void)
{
  AudioWindow window = {0, 0, 16000};
  AiHeuristicConfig cfg = {0.05f};
  AiInferenceResult result = {true, 1.0f, "x", 1.0f};

  AiStatus status = runSpeechHeuristic(window, cfg, &result);

  TEST_ASSERT_EQUAL_INT(AI_STATUS_NO_DATA, status);
  TEST_ASSERT_FALSE(result.speechDetected);
  TEST_ASSERT_EQUAL_STRING("no-audio", result.label);
}

void test_generate_synthetic_pcm16_silence(void)
{
  int16_t samples[16];
  AiStatus status = generateSyntheticPcm16(AI_SYNTHETIC_SILENCE, samples, 16);

  TEST_ASSERT_EQUAL_INT(AI_STATUS_OK, status);
  for (size_t i = 0; i < 16; ++i)
  {
    TEST_ASSERT_EQUAL_INT16(0, samples[i]);
  }
}

void test_generate_synthetic_pcm16_speech(void)
{
  int16_t samples[64];
  AiStatus status = generateSyntheticPcm16(AI_SYNTHETIC_SPEECH, samples, 64);

  TEST_ASSERT_EQUAL_INT(AI_STATUS_OK, status);
  TEST_ASSERT_TRUE(computeRmsPcm16(samples, 64) > 0.10f);
}

void test_run_bootstrap_inference_detects_expected_pattern(void)
{
  AiHeuristicConfig cfg = {0.08f};
  AiInferenceResult result = {false, 0.0f, 0, 0.0f};

  AiStatus status = runBootstrapInference(AI_SYNTHETIC_SILENCE, cfg, &result);
  TEST_ASSERT_EQUAL_INT(AI_STATUS_OK, status);
  TEST_ASSERT_FALSE(result.speechDetected);
  TEST_ASSERT_EQUAL_STRING("silence", result.label);

  status = runBootstrapInference(AI_SYNTHETIC_SPEECH, cfg, &result);
  TEST_ASSERT_EQUAL_INT(AI_STATUS_OK, status);
  TEST_ASSERT_TRUE(result.speechDetected);
  TEST_ASSERT_EQUAL_STRING("speech", result.label);
}

int main(void)
{
  UNITY_BEGIN();

  RUN_TEST(test_backend_label_values);
  RUN_TEST(test_choose_backend_respects_preference_when_available);
  RUN_TEST(test_choose_backend_falls_back_by_priority_and_memory);
  RUN_TEST(test_choose_backend_returns_none_when_nothing_available);
  RUN_TEST(test_compute_rms_pcm16);
  RUN_TEST(test_run_speech_heuristic_detects_speech);
  RUN_TEST(test_run_speech_heuristic_handles_no_data);
  RUN_TEST(test_generate_synthetic_pcm16_silence);
  RUN_TEST(test_generate_synthetic_pcm16_speech);
  RUN_TEST(test_run_bootstrap_inference_detects_expected_pattern);

  return UNITY_END();
}
