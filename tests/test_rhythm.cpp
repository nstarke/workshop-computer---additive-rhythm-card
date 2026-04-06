/*
 * Host-side unit tests for RhythmEngine
 *
 * Build and run (no Pico SDK needed):
 *   cd additive_rhythm/tests
 *   cmake -B build && cmake --build build
 *   ./build/test_rhythm
 *
 * Each test function calls EXPECT() for assertions.  A failing assertion
 * prints the file/line and keeps running so all failures are reported at
 * once.  The process exits with code 1 if any test failed.
 */

#include "../rhythm_engine.h"
#include <cstdio>
#include <cstring>

// ------------------------------------------------------------------
//  Minimal test harness
// ------------------------------------------------------------------

static int  g_failures = 0;
static int  g_checks   = 0;
static const char* g_current_test = "";

#define EXPECT(condition)                                                   \
    do {                                                                    \
        g_checks++;                                                         \
        if (!(condition)) {                                                 \
            g_failures++;                                                   \
            printf("  FAIL  [%s]  %s:%d  (%s)\n",                         \
                   g_current_test, __FILE__, __LINE__, #condition);         \
        }                                                                   \
    } while (0)

#define TEST(name)                                                          \
    static void name();                                                     \
    struct _Reg_##name { _Reg_##name() { g_current_test = #name; name(); } }; \
    static _Reg_##name _reg_##name;                                         \
    static void name()

// ------------------------------------------------------------------
//  Helper: simulate N measure pulses with B beats between each
// ------------------------------------------------------------------
static void runMeasures(RhythmEngine& e, int measures, int beatsInBar,
                        int32_t mutation = 0, int32_t skip = 0)
{
    for (int m = 0; m < measures; m++)
    {
        e.onMeasurePulse(mutation, skip);
        for (int b = 1; b < beatsInBar; b++)
            e.onBeatPulse();
    }
}

// ------------------------------------------------------------------
//  decomposeBeats — group structure
// ------------------------------------------------------------------

TEST(decompose_2_gives_one_group_of_2)
{
    RhythmEngine e;
    e.decomposeBeats(2);
    EXPECT(e.numGroups == 1);
    EXPECT(e.groupSizes[0] == 2);
    EXPECT(e.groupStarts[0] == 0);
}

TEST(decompose_3_gives_one_group_of_3)
{
    RhythmEngine e;
    e.decomposeBeats(3);
    EXPECT(e.numGroups == 1);
    EXPECT(e.groupSizes[0] == 3);
}

TEST(decompose_4_gives_two_groups_of_2)
{
    RhythmEngine e;
    e.decomposeBeats(4);
    EXPECT(e.numGroups == 2);
    EXPECT(e.groupSizes[0] == 2);
    EXPECT(e.groupSizes[1] == 2);
    EXPECT(e.groupStarts[0] == 0);
    EXPECT(e.groupStarts[1] == 2);
}

TEST(decompose_5_gives_2_then_3)
{
    RhythmEngine e;
    e.decomposeBeats(5);
    EXPECT(e.numGroups == 2);
    EXPECT(e.groupSizes[0] == 2);
    EXPECT(e.groupSizes[1] == 3);
    EXPECT(e.groupStarts[1] == 2);
}

TEST(decompose_6_gives_two_groups_of_3)
{
    RhythmEngine e;
    e.decomposeBeats(6);
    EXPECT(e.numGroups == 2);
    EXPECT(e.groupSizes[0] == 3);
    EXPECT(e.groupSizes[1] == 3);
    EXPECT(e.groupStarts[1] == 3);
}

TEST(decompose_7_gives_2_2_3)
{
    RhythmEngine e;
    e.decomposeBeats(7);
    EXPECT(e.numGroups == 3);
    EXPECT(e.groupSizes[0] == 2);
    EXPECT(e.groupSizes[1] == 2);
    EXPECT(e.groupSizes[2] == 3);
    EXPECT(e.groupStarts[2] == 4);
}

TEST(decompose_8_gives_2_3_3)
{
    RhythmEngine e;
    e.decomposeBeats(8);
    EXPECT(e.numGroups == 3);
    EXPECT(e.groupSizes[0] == 2);
    EXPECT(e.groupSizes[1] == 3);
    EXPECT(e.groupSizes[2] == 3);
}

TEST(decompose_9_gives_three_groups_of_3)
{
    RhythmEngine e;
    e.decomposeBeats(9);
    EXPECT(e.numGroups == 3);
    for (int i = 0; i < 3; i++) EXPECT(e.groupSizes[i] == 3);
}

TEST(decompose_12_gives_four_groups_of_3)
{
    RhythmEngine e;
    e.decomposeBeats(12);
    EXPECT(e.numGroups == 4);
    for (int i = 0; i < 4; i++) EXPECT(e.groupSizes[i] == 3);
}

// Group start positions always sum correctly
TEST(decompose_group_starts_are_cumulative)
{
    RhythmEngine e;
    for (int n = 2; n <= 12; n++)
    {
        e.decomposeBeats(n);
        int pos = 0;
        for (int g = 0; g < e.numGroups; g++)
        {
            EXPECT(e.groupStarts[g] == pos);
            pos += e.groupSizes[g];
        }
        EXPECT(pos == n);  // groups must cover exactly n beats
    }
}

// ------------------------------------------------------------------
//  buildBasePatterns — voice placement
// ------------------------------------------------------------------

TEST(patterns_4_4_bass_on_group_downbeats)
{
    // 4 beats → [2,2]; bass drum should be at 0 and 2
    RhythmEngine e;
    e.beatsPerMeasure = 4;
    e.decomposeBeats(4);
    e.buildBasePatterns();

    EXPECT( e.bassDrumBase[0]);
    EXPECT(!e.bassDrumBase[1]);
    EXPECT( e.bassDrumBase[2]);
    EXPECT(!e.bassDrumBase[3]);
}

TEST(patterns_4_4_snare_on_group_upbeats)
{
    // 4 beats → [2,2]; last beat of group 0 = beat 1, last of group 1 = beat 3
    // Beat 0 is excluded (reserved for bass drum), so only beat 1 and 3
    RhythmEngine e;
    e.beatsPerMeasure = 4;
    e.decomposeBeats(4);
    e.buildBasePatterns();

    EXPECT(!e.snareBase[0]);  // beat 0 never has snare
    EXPECT( e.snareBase[1]);
    EXPECT(!e.snareBase[2]);
    EXPECT( e.snareBase[3]);
}

TEST(patterns_4_4_hihat_on_every_beat)
{
    RhythmEngine e;
    e.beatsPerMeasure = 4;
    e.decomposeBeats(4);
    e.buildBasePatterns();

    for (int i = 0; i < 4; i++) EXPECT(e.hihatBase[i]);
}

TEST(patterns_4_4_no_extra_hits_for_groups_of_2)
{
    // Groups of 2 have no middle beat, so extra should be all false in 4/4
    RhythmEngine e;
    e.beatsPerMeasure = 4;
    e.decomposeBeats(4);
    e.buildBasePatterns();

    for (int i = 0; i < 4; i++) EXPECT(!e.extraBase[i]);
}

TEST(patterns_6_8_bass_at_0_and_3)
{
    // 6 beats → [3,3]; group starts at 0 and 3
    RhythmEngine e;
    e.beatsPerMeasure = 6;
    e.decomposeBeats(6);
    e.buildBasePatterns();

    EXPECT( e.bassDrumBase[0]);
    EXPECT(!e.bassDrumBase[1]);
    EXPECT(!e.bassDrumBase[2]);
    EXPECT( e.bassDrumBase[3]);
    EXPECT(!e.bassDrumBase[4]);
    EXPECT(!e.bassDrumBase[5]);
}

TEST(patterns_6_8_snare_at_2_and_5)
{
    RhythmEngine e;
    e.beatsPerMeasure = 6;
    e.decomposeBeats(6);
    e.buildBasePatterns();

    EXPECT(!e.snareBase[0]);
    EXPECT(!e.snareBase[1]);
    EXPECT( e.snareBase[2]);
    EXPECT(!e.snareBase[3]);
    EXPECT(!e.snareBase[4]);
    EXPECT( e.snareBase[5]);
}

TEST(patterns_6_8_extra_at_1_and_4)
{
    // Middle beats of [3,3] groups
    RhythmEngine e;
    e.beatsPerMeasure = 6;
    e.decomposeBeats(6);
    e.buildBasePatterns();

    EXPECT(!e.extraBase[0]);
    EXPECT( e.extraBase[1]);
    EXPECT(!e.extraBase[2]);
    EXPECT(!e.extraBase[3]);
    EXPECT( e.extraBase[4]);
    EXPECT(!e.extraBase[5]);
}

TEST(patterns_7_beat_bass_at_0_2_4)
{
    // 7 beats → [2,2,3]; group starts at 0, 2, 4
    RhythmEngine e;
    e.beatsPerMeasure = 7;
    e.decomposeBeats(7);
    e.buildBasePatterns();

    EXPECT( e.bassDrumBase[0]);
    EXPECT(!e.bassDrumBase[1]);
    EXPECT( e.bassDrumBase[2]);
    EXPECT(!e.bassDrumBase[3]);
    EXPECT( e.bassDrumBase[4]);
    EXPECT(!e.bassDrumBase[5]);
    EXPECT(!e.bassDrumBase[6]);
}

TEST(patterns_7_beat_snare_at_1_3_6)
{
    // Last beats of [2,2,3] at 1, 3, and 6
    RhythmEngine e;
    e.beatsPerMeasure = 7;
    e.decomposeBeats(7);
    e.buildBasePatterns();

    EXPECT(!e.snareBase[0]);
    EXPECT( e.snareBase[1]);
    EXPECT(!e.snareBase[2]);
    EXPECT( e.snareBase[3]);
    EXPECT(!e.snareBase[4]);
    EXPECT(!e.snareBase[5]);
    EXPECT( e.snareBase[6]);
}

TEST(patterns_7_beat_extra_at_5)
{
    // Only the 3-group (starting at beat 4) has a middle beat at 5
    RhythmEngine e;
    e.beatsPerMeasure = 7;
    e.decomposeBeats(7);
    e.buildBasePatterns();

    EXPECT(!e.extraBase[4]);
    EXPECT( e.extraBase[5]);
    EXPECT(!e.extraBase[6]);
}

TEST(beat_0_never_has_snare)
{
    // Regardless of meter, beat 0 should always belong to the bass drum
    RhythmEngine e;
    for (int n = 2; n <= 12; n++)
    {
        e.beatsPerMeasure = n;
        e.decomposeBeats(n);
        e.buildBasePatterns();
        EXPECT(!e.snareBase[0]);
    }
}

// ------------------------------------------------------------------
//  Skip budget
// ------------------------------------------------------------------

TEST(skip_zero_fires_all_hits)
{
    RhythmEngine e;
    // 4/4 default, no skipping
    e.skipBudget = 0;
    e.fireBeat(0);   // bass drum and hi-hat should fire (beat 0 of 4/4)

    EXPECT(e.timerBass  == RhythmEngine::PULSE_DURATION);
    EXPECT(e.timerHihat == RhythmEngine::PULSE_DURATION);
}

TEST(skip_one_consumes_first_hit_only)
{
    RhythmEngine e;
    // In 4/4, beat 0 fires bass drum then hi-hat (in that order)
    e.skipBudget = 1;
    e.fireBeat(0);

    // Bass drum was skipped (consumed the budget)
    EXPECT(e.timerBass  == 0);
    // Hi-hat fires normally (budget already exhausted)
    EXPECT(e.timerHihat == RhythmEngine::PULSE_DURATION);
}

TEST(skip_budget_counts_across_beats)
{
    RhythmEngine e;
    // Set skipBudget = 2: should silence the first 2 individual hits
    e.skipBudget = 2;

    // Beat 0 in 4/4 has bass drum + hi-hat (2 voices)
    e.fireBeat(0);

    EXPECT(e.timerBass  == 0);    // first hit: consumed
    EXPECT(e.timerHihat == 0);    // second hit: consumed
    EXPECT(e.skipBudget == 0);    // budget exhausted

    // Beat 1 has snare + hi-hat; both should now fire freely
    e.fireBeat(1);
    EXPECT(e.timerSnare == RhythmEngine::PULSE_DURATION);
    EXPECT(e.timerHihat == RhythmEngine::PULSE_DURATION);
}

TEST(skip_budget_loaded_from_combined_skip_value)
{
    RhythmEngine e;
    // combinedSkip = 2048 → 2048 >> 8 = 8 initial budget.
    // onMeasurePulse also fires beat 0, which in 4/4 has bass drum + hi-hat
    // (2 active voices), so both consume one token each → 8 - 2 = 6 remain.
    e.onMeasurePulse(0, 2048);
    EXPECT(e.skipBudget == 6);
}

TEST(skip_budget_zero_when_combined_skip_is_zero)
{
    RhythmEngine e;
    e.onMeasurePulse(0, 0);
    EXPECT(e.skipBudget == 0);
}

// ------------------------------------------------------------------
//  Meter detection via onMeasurePulse / onBeatPulse
// ------------------------------------------------------------------

TEST(default_meter_is_4_beats)
{
    RhythmEngine e;
    EXPECT(e.beatsPerMeasure == 4);
}

TEST(meter_updates_after_counting_beats)
{
    RhythmEngine e;

    // First measure: send 6 beats total (1 measure pulse + 5 beat pulses)
    e.onMeasurePulse(0, 0);
    for (int i = 0; i < 5; i++) e.onBeatPulse();

    // Second measure pulse: engine should now detect 6 beats per bar
    bool changed = e.onMeasurePulse(0, 0);
    EXPECT(changed);
    EXPECT(e.beatsPerMeasure == 6);
}

TEST(meter_does_not_update_if_count_unchanged)
{
    RhythmEngine e;

    // Two complete 4-beat measures (default)
    runMeasures(e, 2, 4);

    // Third measure should NOT trigger a meter change
    e.onMeasurePulse(0, 0);
    for (int i = 0; i < 3; i++) e.onBeatPulse();
    bool changed = e.onMeasurePulse(0, 0);
    EXPECT(!changed);
}

TEST(beat_advances_currentBeat)
{
    RhythmEngine e;
    e.onMeasurePulse(0, 0);   // beat 0
    EXPECT(e.currentBeat == 0);

    e.onBeatPulse();           // beat 1
    EXPECT(e.currentBeat == 1);

    e.onBeatPulse();           // beat 2
    EXPECT(e.currentBeat == 2);
}

TEST(measure_pulse_resets_currentBeat_to_zero)
{
    RhythmEngine e;
    e.onMeasurePulse(0, 0);
    e.onBeatPulse();
    e.onBeatPulse();
    EXPECT(e.currentBeat == 2);

    e.onMeasurePulse(0, 0);   // new bar
    EXPECT(e.currentBeat == 0);
}

// ------------------------------------------------------------------
//  Mutation — count driven by combined value
// ------------------------------------------------------------------

TEST(zero_mutation_value_leaves_patterns_unchanged)
{
    RhythmEngine e;
    // 4/4 default
    bool bassBefore[RhythmEngine::MAX_BEATS];
    bool snareBefore[RhythmEngine::MAX_BEATS];
    memcpy(bassBefore,  e.bassDrumActive, sizeof(bassBefore));
    memcpy(snareBefore, e.snareActive,    sizeof(snareBefore));

    e.applyMutations(0);   // 0 >> 9 == 0 mutations

    EXPECT(memcmp(bassBefore,  e.bassDrumActive, 4 * sizeof(bool)) == 0);
    EXPECT(memcmp(snareBefore, e.snareActive,    4 * sizeof(bool)) == 0);
}

TEST(mutation_resets_to_base_before_applying)
{
    RhythmEngine e;
    // Manually dirty the active pattern
    e.bassDrumActive[1] = true;
    e.snareActive[0]    = true;

    e.applyMutations(0);   // 0 mutations: should restore base exactly

    EXPECT(e.bassDrumActive[1] == e.bassDrumBase[1]);
    EXPECT(e.snareActive[0]    == e.snareBase[0]);
}

TEST(hihat_is_never_mutated)
{
    // Run many mutation cycles; hi-hat should always match the base
    RhythmEngine e;
    for (int i = 0; i < 50; i++)
    {
        e.applyMutations(4095);  // maximum mutations
        for (int b = 0; b < e.beatsPerMeasure; b++)
            EXPECT(e.hihatActive[b] == e.hihatBase[b]);
    }
}

// ------------------------------------------------------------------
//  Clamp helper
// ------------------------------------------------------------------

TEST(clamp_stays_within_0_to_4095)
{
    EXPECT(RhythmEngine::clamp(-1)   == 0);
    EXPECT(RhythmEngine::clamp(0)    == 0);
    EXPECT(RhythmEngine::clamp(2048) == 2048);
    EXPECT(RhythmEngine::clamp(4095) == 4095);
    EXPECT(RhythmEngine::clamp(4096) == 4095);
    EXPECT(RhythmEngine::clamp(9999) == 4095);
}

// ------------------------------------------------------------------
//  tickTimers
// ------------------------------------------------------------------

TEST(tick_timers_decrement_each_call)
{
    RhythmEngine e;
    e.timerBass  = 3;
    e.timerSnare = 1;
    e.timerHihat = 0;
    e.timerExtra = 100;

    e.tickTimers();

    EXPECT(e.timerBass  == 2);
    EXPECT(e.timerSnare == 0);
    EXPECT(e.timerHihat == 0);   // already 0, stays 0
    EXPECT(e.timerExtra == 99);
}

TEST(tick_timers_do_not_go_below_zero)
{
    RhythmEngine e;
    e.timerBass = 0;
    e.tickTimers();
    EXPECT(e.timerBass == 0);
}

// ------------------------------------------------------------------
//  Entry point
// ------------------------------------------------------------------

int main()
{
    printf("Running %d checks...\n", g_checks);

    if (g_failures == 0)
        printf("All %d checks passed.\n", g_checks);
    else
        printf("%d / %d checks FAILED.\n", g_failures, g_checks);

    return g_failures > 0 ? 1 : 0;
}
