#include "doorbell_logic.h"

#include <cctype>
#include <cstring>

namespace
{
  constexpr int kConsoleCommandMaxLen = 31;

  int normalizeTrackCount(int detectedCount)
  {
    return detectedCount > 0 ? detectedCount : 0;
  }

  int copyTrimmedLower(const char *input, char *output, int outputSize)
  {
    if (input == nullptr || output == nullptr || outputSize < 2)
    {
      return 0;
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

    int index = 0;
    for (const char *cursor = start; cursor < end && index < outputSize - 1; ++cursor)
    {
      output[index++] = static_cast<char>(std::tolower(static_cast<unsigned char>(*cursor)));
    }

    output[index] = '\0';
    return index;
  }
} // namespace

CatalogDecision decideCatalog(int indexedDetectedCount, int folderDetectedCount)
{
  CatalogDecision decision;
  decision.indexedTrackCount = normalizeTrackCount(indexedDetectedCount);
  decision.folderTrackCount = normalizeTrackCount(folderDetectedCount);

  if (decision.indexedTrackCount > 0)
  {
    decision.playbackMode = PLAYBACK_INDEXED;
  }
  else if (decision.folderTrackCount > 0)
  {
    decision.playbackMode = PLAYBACK_FOLDER_01;
  }
  else
  {
    decision.playbackMode = PLAYBACK_NONE;
  }

  decision.activeTrackCount =
      activeTrackCountForMode(decision.playbackMode, decision.indexedTrackCount, decision.folderTrackCount);

  return decision;
}

int activeTrackCountForMode(PlaybackMode mode, int indexedTrackCount, int folderTrackCount)
{
  if (mode == PLAYBACK_INDEXED)
  {
    return indexedTrackCount > 0 ? indexedTrackCount : 0;
  }

  if (mode == PLAYBACK_FOLDER_01)
  {
    return folderTrackCount > 0 ? folderTrackCount : 0;
  }

  return 0;
}

int chooseTrackFromInclusiveRandom(int activeTrackCount, int randomInclusiveTrack)
{
  if (activeTrackCount < 1)
  {
    return 0;
  }

  if (activeTrackCount == 1)
  {
    return 1;
  }

  if (randomInclusiveTrack < 1)
  {
    return 1;
  }

  if (randomInclusiveTrack > activeTrackCount)
  {
    return activeTrackCount;
  }

  return randomInclusiveTrack;
}

int folderForTriggerIntent(TriggerIntent intent)
{
  if (intent == TRIGGER_INTENT_GOODBYE)
  {
    return AUDIO_FOLDER_GOODBYE;
  }

  return AUDIO_FOLDER_GREETING;
}

TriggerIntent nextIntentForSingleSensorMode(SingleSensorIntentMode mode, TriggerIntent lastIntent)
{
  if (mode == SINGLE_SENSOR_INTENT_GOODBYE_ONLY)
  {
    return TRIGGER_INTENT_GOODBYE;
  }

  if (mode == SINGLE_SENSOR_INTENT_ALTERNATE)
  {
    return lastIntent == TRIGGER_INTENT_GREETING ? TRIGGER_INTENT_GOODBYE : TRIGGER_INTENT_GREETING;
  }

  return TRIGGER_INTENT_GREETING;
}

int trackCountForIntent(TriggerIntent intent, int greetingTrackCount, int goodbyeTrackCount)
{
  if (intent == TRIGGER_INTENT_GOODBYE)
  {
    return goodbyeTrackCount > 0 ? goodbyeTrackCount : 0;
  }

  return greetingTrackCount > 0 ? greetingTrackCount : 0;
}

bool isInWarmup(unsigned long nowMs, unsigned long warmupMs)
{
  return nowMs < warmupMs;
}

bool isDebounceActive(unsigned long nowMs, unsigned long lastEventTimeMs, unsigned long debounceMs)
{
  return (nowMs - lastEventTimeMs) < debounceMs;
}

bool shouldTriggerMotionPlayback(bool sensorIsHigh,
                                 unsigned long nowMs,
                                 unsigned long warmupMs,
                                 unsigned long lastEventTimeMs,
                                 unsigned long debounceMs)
{
  if (!sensorIsHigh)
  {
    return false;
  }

  if (isInWarmup(nowMs, warmupMs))
  {
    return false;
  }

  if (isDebounceActive(nowMs, lastEventTimeMs, debounceMs))
  {
    return false;
  }

  return true;
}

bool shouldRunStartupCatalogScan(bool dfPlayerReady,
                                 bool startupCatalogDone,
                                 unsigned long nowMs,
                                 unsigned long dfReadyTimeMs,
                                 unsigned long settleDelayMs)
{
  if (!dfPlayerReady || startupCatalogDone)
  {
    return false;
  }

  return (nowMs - dfReadyTimeMs) >= settleDelayMs;
}

ConsoleCommand parseConsoleCommand(const char *line)
{
  char normalized[kConsoleCommandMaxLen + 1] = {0};
  int length = copyTrimmedLower(line, normalized, kConsoleCommandMaxLen + 1);

  if (length == 0)
  {
    return CONSOLE_COMMAND_NONE;
  }

  if (std::strcmp(normalized, "help") == 0 || std::strcmp(normalized, "?") == 0)
  {
    return CONSOLE_COMMAND_HELP;
  }

  if (std::strcmp(normalized, "status") == 0)
  {
    return CONSOLE_COMMAND_STATUS;
  }

  if (std::strcmp(normalized, "play") == 0)
  {
    return CONSOLE_COMMAND_PLAY;
  }

  if (std::strcmp(normalized, "greet") == 0 || std::strcmp(normalized, "hello") == 0)
  {
    return CONSOLE_COMMAND_GREET;
  }

  if (std::strcmp(normalized, "goodbye") == 0 || std::strcmp(normalized, "bye") == 0)
  {
    return CONSOLE_COMMAND_GOODBYE;
  }

  if (std::strcmp(normalized, "refresh") == 0)
  {
    return CONSOLE_COMMAND_REFRESH;
  }

  return CONSOLE_COMMAND_NONE;
}
