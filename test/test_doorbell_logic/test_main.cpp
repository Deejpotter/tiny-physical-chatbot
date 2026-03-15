#include <limits>

#include <unity.h>

#include "doorbell_logic.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void test_decide_catalog_prefers_indexed_when_both_present(void)
{
  CatalogDecision decision = decideCatalog(7, 3);

  TEST_ASSERT_EQUAL_INT(7, decision.indexedTrackCount);
  TEST_ASSERT_EQUAL_INT(3, decision.folderTrackCount);
  TEST_ASSERT_EQUAL_INT(PLAYBACK_INDEXED, decision.playbackMode);
  TEST_ASSERT_EQUAL_INT(7, decision.activeTrackCount);
}

void test_decide_catalog_uses_folder_fallback_when_indexed_unavailable(void)
{
  CatalogDecision decision = decideCatalog(-1, 2);

  TEST_ASSERT_EQUAL_INT(0, decision.indexedTrackCount);
  TEST_ASSERT_EQUAL_INT(2, decision.folderTrackCount);
  TEST_ASSERT_EQUAL_INT(PLAYBACK_FOLDER_01, decision.playbackMode);
  TEST_ASSERT_EQUAL_INT(2, decision.activeTrackCount);
}

void test_decide_catalog_returns_none_when_no_files_detected(void)
{
  CatalogDecision decision = decideCatalog(0, 0);

  TEST_ASSERT_EQUAL_INT(0, decision.indexedTrackCount);
  TEST_ASSERT_EQUAL_INT(0, decision.folderTrackCount);
  TEST_ASSERT_EQUAL_INT(PLAYBACK_NONE, decision.playbackMode);
  TEST_ASSERT_EQUAL_INT(0, decision.activeTrackCount);
}

void test_active_track_count_for_mode_respects_selected_mode(void)
{
  TEST_ASSERT_EQUAL_INT(5, activeTrackCountForMode(PLAYBACK_INDEXED, 5, 2));
  TEST_ASSERT_EQUAL_INT(2, activeTrackCountForMode(PLAYBACK_FOLDER_01, 5, 2));
  TEST_ASSERT_EQUAL_INT(0, activeTrackCountForMode(PLAYBACK_NONE, 5, 2));
}

void test_choose_track_returns_zero_when_no_tracks_exist(void)
{
  TEST_ASSERT_EQUAL_INT(0, chooseTrackFromInclusiveRandom(0, 1));
  TEST_ASSERT_EQUAL_INT(0, chooseTrackFromInclusiveRandom(-4, 1));
}

void test_choose_track_returns_one_when_only_one_track_exists(void)
{
  TEST_ASSERT_EQUAL_INT(1, chooseTrackFromInclusiveRandom(1, -100));
  TEST_ASSERT_EQUAL_INT(1, chooseTrackFromInclusiveRandom(1, 999));
}

void test_choose_track_clamps_out_of_range_values(void)
{
  TEST_ASSERT_EQUAL_INT(1, chooseTrackFromInclusiveRandom(4, -1));
  TEST_ASSERT_EQUAL_INT(1, chooseTrackFromInclusiveRandom(4, 0));
  TEST_ASSERT_EQUAL_INT(4, chooseTrackFromInclusiveRandom(4, 9));
}

void test_choose_track_keeps_valid_random_track(void)
{
  TEST_ASSERT_EQUAL_INT(3, chooseTrackFromInclusiveRandom(4, 3));
}

void test_folder_mapping_for_trigger_intent(void)
{
  TEST_ASSERT_EQUAL_INT(AUDIO_FOLDER_GREETING, folderForTriggerIntent(TRIGGER_INTENT_GREETING));
  TEST_ASSERT_EQUAL_INT(AUDIO_FOLDER_GOODBYE, folderForTriggerIntent(TRIGGER_INTENT_GOODBYE));
}

void test_next_intent_mode_greeting_only(void)
{
  TEST_ASSERT_EQUAL_INT(TRIGGER_INTENT_GREETING,
                        nextIntentForSingleSensorMode(SINGLE_SENSOR_INTENT_GREETING_ONLY, TRIGGER_INTENT_GREETING));
  TEST_ASSERT_EQUAL_INT(TRIGGER_INTENT_GREETING,
                        nextIntentForSingleSensorMode(SINGLE_SENSOR_INTENT_GREETING_ONLY, TRIGGER_INTENT_GOODBYE));
}

void test_next_intent_mode_goodbye_only(void)
{
  TEST_ASSERT_EQUAL_INT(TRIGGER_INTENT_GOODBYE,
                        nextIntentForSingleSensorMode(SINGLE_SENSOR_INTENT_GOODBYE_ONLY, TRIGGER_INTENT_GREETING));
  TEST_ASSERT_EQUAL_INT(TRIGGER_INTENT_GOODBYE,
                        nextIntentForSingleSensorMode(SINGLE_SENSOR_INTENT_GOODBYE_ONLY, TRIGGER_INTENT_GOODBYE));
}

void test_next_intent_mode_alternate(void)
{
  TEST_ASSERT_EQUAL_INT(TRIGGER_INTENT_GOODBYE,
                        nextIntentForSingleSensorMode(SINGLE_SENSOR_INTENT_ALTERNATE, TRIGGER_INTENT_GREETING));
  TEST_ASSERT_EQUAL_INT(TRIGGER_INTENT_GREETING,
                        nextIntentForSingleSensorMode(SINGLE_SENSOR_INTENT_ALTERNATE, TRIGGER_INTENT_GOODBYE));
}

void test_track_count_for_intent(void)
{
  TEST_ASSERT_EQUAL_INT(4, trackCountForIntent(TRIGGER_INTENT_GREETING, 4, 2));
  TEST_ASSERT_EQUAL_INT(2, trackCountForIntent(TRIGGER_INTENT_GOODBYE, 4, 2));
  TEST_ASSERT_EQUAL_INT(0, trackCountForIntent(TRIGGER_INTENT_GREETING, 0, 2));
  TEST_ASSERT_EQUAL_INT(0, trackCountForIntent(TRIGGER_INTENT_GOODBYE, 4, 0));
}

void test_is_in_warmup_until_threshold(void)
{
  TEST_ASSERT_TRUE(isInWarmup(0, 30000));
  TEST_ASSERT_TRUE(isInWarmup(29999, 30000));
  TEST_ASSERT_FALSE(isInWarmup(30000, 30000));
}

void test_debounce_active_when_elapsed_is_less_than_threshold(void)
{
  TEST_ASSERT_TRUE(isDebounceActive(4000, 1000, 4001));
  TEST_ASSERT_TRUE(isDebounceActive(4000, 1000, 3001));
}

void test_debounce_inactive_when_elapsed_reaches_threshold(void)
{
  TEST_ASSERT_FALSE(isDebounceActive(5000, 1000, 4000));
}

void test_debounce_is_rollover_safe(void)
{
  const unsigned long maxValue = std::numeric_limits<unsigned long>::max();

  // Simulate wrap: now is small, last event was right before overflow.
  TEST_ASSERT_TRUE(isDebounceActive(15, maxValue - 5, 30));
  TEST_ASSERT_FALSE(isDebounceActive(200, maxValue - 5, 30));
}

void test_should_trigger_requires_high_signal(void)
{
  TEST_ASSERT_FALSE(shouldTriggerMotionPlayback(false, 45000, 30000, 1000, 4000));
}

void test_should_trigger_blocks_warmup_and_debounce(void)
{
  TEST_ASSERT_FALSE(shouldTriggerMotionPlayback(true, 1000, 30000, 0, 4000));
  TEST_ASSERT_FALSE(shouldTriggerMotionPlayback(true, 4500, 3000, 1000, 4000));
}

void test_should_trigger_allows_event_after_guards_clear(void)
{
  TEST_ASSERT_TRUE(shouldTriggerMotionPlayback(true, 45001, 30000, 0, 4000));
}

void test_should_run_startup_scan_only_when_ready_not_done_and_settled(void)
{
  TEST_ASSERT_FALSE(shouldRunStartupCatalogScan(false, false, 10000, 0, 5000));
  TEST_ASSERT_FALSE(shouldRunStartupCatalogScan(true, true, 10000, 0, 5000));
  TEST_ASSERT_FALSE(shouldRunStartupCatalogScan(true, false, 4999, 0, 5000));
  TEST_ASSERT_TRUE(shouldRunStartupCatalogScan(true, false, 5000, 0, 5000));
}

void test_startup_scan_schedule_is_rollover_safe(void)
{
  const unsigned long maxValue = std::numeric_limits<unsigned long>::max();

  // now=10 means 16 ms elapsed since max-5.
  TEST_ASSERT_TRUE(shouldRunStartupCatalogScan(true, false, 10, maxValue - 5, 5));
  TEST_ASSERT_FALSE(shouldRunStartupCatalogScan(true, false, 10, maxValue - 5, 20));
}

void test_parse_console_command_accepts_known_commands_case_insensitive(void)
{
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_HELP, parseConsoleCommand("help"));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_HELP, parseConsoleCommand(" ? "));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_STATUS, parseConsoleCommand("STATUS"));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_PLAY, parseConsoleCommand(" Play "));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_GREET, parseConsoleCommand("hello"));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_GOODBYE, parseConsoleCommand("BYE"));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_REFRESH, parseConsoleCommand("refresh"));
}

void test_parse_console_command_returns_none_for_unknown_or_empty(void)
{
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_NONE, parseConsoleCommand(nullptr));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_NONE, parseConsoleCommand(""));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_NONE, parseConsoleCommand("   \t"));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_NONE, parseConsoleCommand("play now"));
  TEST_ASSERT_EQUAL_INT(CONSOLE_COMMAND_NONE, parseConsoleCommand("unknown"));
}

int main(void)
{
  UNITY_BEGIN();

  RUN_TEST(test_decide_catalog_prefers_indexed_when_both_present);
  RUN_TEST(test_decide_catalog_uses_folder_fallback_when_indexed_unavailable);
  RUN_TEST(test_decide_catalog_returns_none_when_no_files_detected);
  RUN_TEST(test_active_track_count_for_mode_respects_selected_mode);

  RUN_TEST(test_choose_track_returns_zero_when_no_tracks_exist);
  RUN_TEST(test_choose_track_returns_one_when_only_one_track_exists);
  RUN_TEST(test_choose_track_clamps_out_of_range_values);
  RUN_TEST(test_choose_track_keeps_valid_random_track);
  RUN_TEST(test_folder_mapping_for_trigger_intent);
  RUN_TEST(test_next_intent_mode_greeting_only);
  RUN_TEST(test_next_intent_mode_goodbye_only);
  RUN_TEST(test_next_intent_mode_alternate);
  RUN_TEST(test_track_count_for_intent);

  RUN_TEST(test_is_in_warmup_until_threshold);
  RUN_TEST(test_debounce_active_when_elapsed_is_less_than_threshold);
  RUN_TEST(test_debounce_inactive_when_elapsed_reaches_threshold);
  RUN_TEST(test_debounce_is_rollover_safe);

  RUN_TEST(test_should_trigger_requires_high_signal);
  RUN_TEST(test_should_trigger_blocks_warmup_and_debounce);
  RUN_TEST(test_should_trigger_allows_event_after_guards_clear);

  RUN_TEST(test_should_run_startup_scan_only_when_ready_not_done_and_settled);
  RUN_TEST(test_startup_scan_schedule_is_rollover_safe);
  RUN_TEST(test_parse_console_command_accepts_known_commands_case_insensitive);
  RUN_TEST(test_parse_console_command_returns_none_for_unknown_or_empty);

  return UNITY_END();
}
