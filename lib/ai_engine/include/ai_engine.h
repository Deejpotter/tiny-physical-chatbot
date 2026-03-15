#ifndef AI_ENGINE_H
#define AI_ENGINE_H

#include <stddef.h>
#include <stdint.h>

enum AiBackend
{
  AI_BACKEND_NONE = 0,
  AI_BACKEND_ESP_SR,
  AI_BACKEND_TFLM,
  AI_BACKEND_EDGE_IMPULSE
};

enum AiStatus
{
  AI_STATUS_OK = 0,
  AI_STATUS_INVALID_ARGUMENT,
  AI_STATUS_NO_DATA
};

struct AudioWindow
{
  const int16_t *samples;
  size_t sampleCount;
  int sampleRateHz;
};

struct AiHeuristicConfig
{
  float speechRmsThreshold;
};

struct AiInferenceResult
{
  bool speechDetected;
  float rms;
  const char *label;
  float confidence;
};

enum AiSyntheticPattern
{
  AI_SYNTHETIC_SILENCE = 0,
  AI_SYNTHETIC_SPEECH
};

// Returns human-readable backend label for diagnostics and docs.
const char *backendLabel(AiBackend backend);

// Picks a backend using explicit preference and available memory.
AiBackend chooseBackend(AiBackend preferred,
                        bool espSrAvailable,
                        bool tflmAvailable,
                        bool edgeImpulseAvailable,
                        size_t freePsramBytes);

// Computes RMS energy from PCM16 audio; returns 0.0 for empty buffers.
float computeRmsPcm16(const int16_t *samples, size_t sampleCount);

// Runs lightweight speech/no-speech heuristic for bring-up and tests.
AiStatus runSpeechHeuristic(const AudioWindow &window,
                            const AiHeuristicConfig &config,
                            AiInferenceResult *outResult);

// Generates deterministic PCM16 samples for AI bootstrap without hardware I/O.
AiStatus generateSyntheticPcm16(AiSyntheticPattern pattern,
                                int16_t *outSamples,
                                size_t sampleCount);

// Runs one end-to-end bootstrap inference using synthetic audio data.
AiStatus runBootstrapInference(AiSyntheticPattern pattern,
                               const AiHeuristicConfig &config,
                               AiInferenceResult *outResult);

#endif
