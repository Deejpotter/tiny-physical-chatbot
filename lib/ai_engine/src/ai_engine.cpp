#include "ai_engine.h"

#include <math.h>

namespace
{
float clamp01(float value)
{
  if (value < 0.0f)
  {
    return 0.0f;
  }
  if (value > 1.0f)
  {
    return 1.0f;
  }
  return value;
}

int16_t clampToPcm16(int32_t value)
{
  if (value > 32767)
  {
    return 32767;
  }
  if (value < -32768)
  {
    return -32768;
  }
  return (int16_t)value;
}
} // namespace

const char *backendLabel(AiBackend backend)
{
  if (backend == AI_BACKEND_ESP_SR)
  {
    return "ESP-SR";
  }
  if (backend == AI_BACKEND_TFLM)
  {
    return "TFLM";
  }
  if (backend == AI_BACKEND_EDGE_IMPULSE)
  {
    return "Edge Impulse";
  }
  return "None";
}

AiBackend chooseBackend(AiBackend preferred,
                        bool espSrAvailable,
                        bool tflmAvailable,
                        bool edgeImpulseAvailable,
                        size_t freePsramBytes)
{
  const size_t minTflmPsramBytes = 512u * 1024u;
  const size_t minEspSrPsramBytes = 1024u * 1024u;

  // Respect explicit preference when dependency and memory constraints are met.
  if (preferred == AI_BACKEND_ESP_SR && espSrAvailable && freePsramBytes >= minEspSrPsramBytes)
  {
    return AI_BACKEND_ESP_SR;
  }
  if (preferred == AI_BACKEND_TFLM && tflmAvailable && freePsramBytes >= minTflmPsramBytes)
  {
    return AI_BACKEND_TFLM;
  }
  if (preferred == AI_BACKEND_EDGE_IMPULSE && edgeImpulseAvailable)
  {
    return AI_BACKEND_EDGE_IMPULSE;
  }

  // Default priority for this project:
  // 1) ESP-SR for production speech pipeline on Espressif silicon
  // 2) TFLM for model portability and custom models
  // 3) Edge Impulse for fast exported prototypes
  if (espSrAvailable && freePsramBytes >= minEspSrPsramBytes)
  {
    return AI_BACKEND_ESP_SR;
  }
  if (tflmAvailable && freePsramBytes >= minTflmPsramBytes)
  {
    return AI_BACKEND_TFLM;
  }
  if (edgeImpulseAvailable)
  {
    return AI_BACKEND_EDGE_IMPULSE;
  }

  return AI_BACKEND_NONE;
}

float computeRmsPcm16(const int16_t *samples, size_t sampleCount)
{
  if (samples == 0 || sampleCount == 0)
  {
    return 0.0f;
  }

  double sumSquares = 0.0;
  for (size_t i = 0; i < sampleCount; ++i)
  {
    const double normalized = (double)samples[i] / 32768.0;
    sumSquares += normalized * normalized;
  }

  return (float)sqrt(sumSquares / (double)sampleCount);
}

AiStatus runSpeechHeuristic(const AudioWindow &window,
                            const AiHeuristicConfig &config,
                            AiInferenceResult *outResult)
{
  if (outResult == 0)
  {
    return AI_STATUS_INVALID_ARGUMENT;
  }

  if (window.samples == 0 || window.sampleCount == 0 || window.sampleRateHz <= 0)
  {
    outResult->speechDetected = false;
    outResult->rms = 0.0f;
    outResult->label = "no-audio";
    outResult->confidence = 0.0f;
    return AI_STATUS_NO_DATA;
  }

  const float rms = computeRmsPcm16(window.samples, window.sampleCount);
  const float threshold = config.speechRmsThreshold > 0.0f ? config.speechRmsThreshold : 0.02f;

  outResult->rms = rms;
  outResult->speechDetected = rms >= threshold;
  outResult->label = outResult->speechDetected ? "speech" : "silence";

  // Confidence is a normalized distance above threshold for quick diagnostics.
  const float scale = threshold > 0.0f ? threshold : 1.0f;
  outResult->confidence = clamp01((rms - threshold) / scale + 0.5f);

  return AI_STATUS_OK;
}

AiStatus generateSyntheticPcm16(AiSyntheticPattern pattern,
                                int16_t *outSamples,
                                size_t sampleCount)
{
  if (outSamples == 0 || sampleCount == 0)
  {
    return AI_STATUS_INVALID_ARGUMENT;
  }

  if (pattern == AI_SYNTHETIC_SILENCE)
  {
    for (size_t i = 0; i < sampleCount; ++i)
    {
      outSamples[i] = 0;
    }
    return AI_STATUS_OK;
  }

  // Speech-like waveform: alternating voiced envelope with mild noise-like jitter.
  for (size_t i = 0; i < sampleCount; ++i)
  {
    const int32_t carrier = (i % 24u) < 12u ? 12000 : -12000;
    const int32_t envelope = (i % 80u) < 40u ? 1 : 2;
    const int32_t jitter = (int32_t)((i * 37u) % 1600u) - 800;
    outSamples[i] = clampToPcm16((carrier / envelope) + jitter);
  }

  return AI_STATUS_OK;
}

AiStatus runBootstrapInference(AiSyntheticPattern pattern,
                               const AiHeuristicConfig &config,
                               AiInferenceResult *outResult)
{
  if (outResult == 0)
  {
    return AI_STATUS_INVALID_ARGUMENT;
  }

  const int sampleRateHz = 16000;
  const size_t sampleCount = 160;
  int16_t samples[sampleCount];

  AiStatus synthStatus = generateSyntheticPcm16(pattern, samples, sampleCount);
  if (synthStatus != AI_STATUS_OK)
  {
    return synthStatus;
  }

  AudioWindow window = {samples, sampleCount, sampleRateHz};
  return runSpeechHeuristic(window, config, outResult);
}
