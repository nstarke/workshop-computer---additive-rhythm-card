#pragma once

/*
 * RhythmEngine — pure algorithmic core of the Additive Rhythm Generator
 *
 * No hardware dependencies; all inputs are passed as plain integers.
 * This makes it possible to unit-test on any host platform without the
 * Pico SDK or ComputerCard.
 *
 * The ComputerCard wrapper in main.cpp owns one of these, feeds it
 * hardware readings on each sample tick, and drives the physical outputs
 * from the timer fields.
 */

#include <cstdint>

struct RhythmEngine
{
    // ------------------------------------------------------------------
    //  Constants
    // ------------------------------------------------------------------

    static constexpr int MAX_BEATS      = 16;
    static constexpr int MAX_GROUPS     = 8;
    // 480 samples at 48 kHz ≈ 10 ms trigger pulse
    static constexpr int PULSE_DURATION = 480;

    // ------------------------------------------------------------------
    //  Beat / measure tracking
    // ------------------------------------------------------------------

    // Beat pulses counted since the last measure pulse.
    // The measure pulse is beat 0, so beatsPerMeasure = beatCount + 1.
    int beatCount;

    // Detected (or default) number of beats per bar.
    int beatsPerMeasure;

    // Which beat we are on right now within the bar (0-indexed).
    int currentBeat;

    // Cycles 0-3; when it wraps back to 0 a mutation is applied.
    int measureNumber;

    // ------------------------------------------------------------------
    //  Additive sub-group decomposition
    // ------------------------------------------------------------------

    int numGroups;
    int groupSizes[MAX_GROUPS];   // 2 or 3
    int groupStarts[MAX_GROUPS];  // cumulative beat offset of each group

    // ------------------------------------------------------------------
    //  Rhythm patterns
    //  base*   = canonical pattern from sub-group shape (never mutated)
    //  active* = pattern currently playing (may be mutated)
    // ------------------------------------------------------------------

    bool bassDrumBase[MAX_BEATS];
    bool snareBase[MAX_BEATS];
    bool hihatBase[MAX_BEATS];
    bool extraBase[MAX_BEATS];

    bool bassDrumActive[MAX_BEATS];
    bool snareActive[MAX_BEATS];
    bool hihatActive[MAX_BEATS];
    bool extraActive[MAX_BEATS];

    // ------------------------------------------------------------------
    //  Output trigger timers
    //  High while > 0, decremented each sample tick.
    // ------------------------------------------------------------------

    int timerBass;    // → Pulse Out 1 (bass drum)
    int timerSnare;   // → Pulse Out 2 (snare)
    int timerHihat;   // → CV Out 1    (hi-hat)
    int timerExtra;   // → CV Out 2    (extra percussion)

    // ------------------------------------------------------------------
    //  Skip budget
    //  Loaded at measure start from the Knob X + CV In 2 combined value.
    //  Each hit that would fire consumes one token; zero tokens = no skip.
    // ------------------------------------------------------------------

    int skipBudget;

    // ------------------------------------------------------------------
    //  Random number generator (linear congruential, 32-bit)
    // ------------------------------------------------------------------

    uint32_t rngState;

    // Returns a pseudo-random integer in [0, max-1].
    int rnd(int max)
    {
        rngState = 1664525u * rngState + 1013904223u;
        return (int)((rngState >> 16) % (uint32_t)max);
    }

    // ------------------------------------------------------------------
    //  Constructor
    // ------------------------------------------------------------------

    explicit RhythmEngine(uint32_t seed = 42)
        : beatCount(0)
        , beatsPerMeasure(4)
        , currentBeat(0)
        , measureNumber(0)
        , numGroups(0)
        , timerBass(0)
        , timerSnare(0)
        , timerHihat(0)
        , timerExtra(0)
        , skipBudget(0)
        , rngState(seed == 0 ? 0xDEADBEEFu : seed)
    {
        // Initialise all pattern arrays to false / true as appropriate
        for (int i = 0; i < MAX_BEATS; i++)
        {
            bassDrumBase[i]   = bassDrumActive[i] = false;
            snareBase[i]      = snareActive[i]     = false;
            hihatBase[i]      = hihatActive[i]     = true;
            extraBase[i]      = extraActive[i]     = false;
        }

        // Boot with a 4/4 default so the module works without a measure clock
        decomposeBeats(4);
        buildBasePatterns();
        resetToBase();
    }

    // ------------------------------------------------------------------
    //  Aksak decomposition: split n beats into groups of 2 and 3
    //
    //  Short groups are placed first, matching the "limping" feel of
    //  Balkan and Middle-Eastern additive meters:
    //    n % 3 == 0  →  all 3s           (6 → [3,3])
    //    n % 3 == 2  →  one 2, rest 3s   (5 → [2,3])
    //    n % 3 == 1  →  two 2s, rest 3s  (7 → [2,2,3])
    // ------------------------------------------------------------------
    void decomposeBeats(int n)
    {
        if (n < 2)         n = 2;
        if (n > MAX_BEATS) n = MAX_BEATS;

        numGroups = 0;
        int remaining = n;

        if (n % 3 == 1)
        {
            groupSizes[numGroups++] = 2;
            groupSizes[numGroups++] = 2;
            remaining -= 4;
        }
        else if (n % 3 == 2)
        {
            groupSizes[numGroups++] = 2;
            remaining -= 2;
        }

        while (remaining >= 3)
        {
            groupSizes[numGroups++] = 3;
            remaining -= 3;
        }

        groupStarts[0] = 0;
        for (int i = 1; i < numGroups; i++)
            groupStarts[i] = groupStarts[i-1] + groupSizes[i-1];
    }

    // ------------------------------------------------------------------
    //  Build base patterns from the current sub-group layout
    //
    //  Bass drum  — first beat of every sub-group
    //  Snare      — last  beat of every sub-group (not beat 0)
    //  Hi-hat     — every beat
    //  Extra perc — middle beat of 3-beat sub-groups only
    // ------------------------------------------------------------------
    void buildBasePatterns()
    {
        for (int i = 0; i < beatsPerMeasure; i++)
        {
            bassDrumBase[i] = false;
            snareBase[i]    = false;
            hihatBase[i]    = true;
            extraBase[i]    = false;
        }

        for (int g = 0; g < numGroups; g++)
        {
            int start = groupStarts[g];
            int size  = groupSizes[g];

            bassDrumBase[start] = true;

            // Skip beat 0 for snare — the downbeat belongs to the bass drum
            int lastBeat = start + size - 1;
            if (lastBeat > 0)
                snareBase[lastBeat] = true;

            // The "and" of a triplet cell
            if (size == 3)
                extraBase[start + 1] = true;
        }
    }

    // Copy base → active (no mutations).
    void resetToBase()
    {
        for (int i = 0; i < beatsPerMeasure; i++)
        {
            bassDrumActive[i] = bassDrumBase[i];
            snareActive[i]    = snareBase[i];
            hihatActive[i]    = hihatBase[i];
            extraActive[i]    = extraBase[i];
        }
    }

    // ------------------------------------------------------------------
    //  Apply mutations to the active pattern
    //
    //  combinedMutation  — (KnobVal(Main) + CVIn1()) clamped 0-4095
    //    Right-shifted by 9 → 0-7 mutations this phrase.
    //
    //  Resets to base first so mutations don't compound across phrases.
    //  The hi-hat is left untouched; mutations affect bass, snare, extra.
    //  Mutation types: flip (toggle), drop (silence), add (trigger).
    // ------------------------------------------------------------------
    void applyMutations(int32_t combinedMutation)
    {
        resetToBase();

        int mutCount = (int)(combinedMutation >> 9);   // 0-7

        for (int m = 0; m < mutCount; m++)
        {
            int voice   = rnd(3);   // 0=bass, 1=snare, 2=extra
            int beat    = rnd(beatsPerMeasure);
            int mutType = rnd(3);   // 0=flip, 1=drop, 2=add

            bool* pat;
            switch (voice)
            {
                case 0:  pat = bassDrumActive; break;
                case 1:  pat = snareActive;    break;
                default: pat = extraActive;    break;
            }

            switch (mutType)
            {
                case 0: pat[beat] = !pat[beat]; break;
                case 1: pat[beat] = false;      break;
                case 2: pat[beat] = true;       break;
            }
        }
    }

    // ------------------------------------------------------------------
    //  Fire trigger outputs for one beat position
    //
    //  Each active voice consumes one skip token; if the budget is zero
    //  the timer is armed normally.  Order: bass → snare → hi-hat → extra.
    // ------------------------------------------------------------------
    void fireBeat(int beat)
    {
        if (beat < 0 || beat >= beatsPerMeasure) return;

#define TRY_FIRE(active, timer)          \
        if (active) {                    \
            if (skipBudget > 0) {        \
                skipBudget--;            \
            } else {                     \
                timer = PULSE_DURATION;  \
            }                            \
        }

        TRY_FIRE(bassDrumActive[beat], timerBass)
        TRY_FIRE(snareActive[beat],    timerSnare)
        TRY_FIRE(hihatActive[beat],    timerHihat)
        TRY_FIRE(extraActive[beat],    timerExtra)

#undef TRY_FIRE
    }

    // Decrement all output timers by one sample.
    void tickTimers()
    {
        if (timerBass  > 0) timerBass--;
        if (timerSnare > 0) timerSnare--;
        if (timerHihat > 0) timerHihat--;
        if (timerExtra > 0) timerExtra--;
    }

    // ------------------------------------------------------------------
    //  Event handlers — called by the ComputerCard wrapper on each edge
    // ------------------------------------------------------------------

    // Call on a rising edge of Pulse In 2 (measure / bar clock).
    //
    // combinedMutation — (KnobVal(Main) + CVIn1()) clamped to 0-4095
    // combinedSkip     — (KnobVal(X)    + CVIn2()) clamped to 0-4095
    //
    // Returns true if beatsPerMeasure changed (useful for testing).
    bool onMeasurePulse(int32_t combinedMutation, int32_t combinedSkip)
    {
        bool meterChanged = false;

        int detected = beatCount + 1;
        if (beatCount > 0 && detected != beatsPerMeasure
            && detected >= 2 && detected <= MAX_BEATS)
        {
            beatsPerMeasure = detected;
            decomposeBeats(beatsPerMeasure);
            buildBasePatterns();
            resetToBase();
            measureNumber = 0;
            meterChanged  = true;
        }

        // Skip budget for this measure: 0-4095 → 0-15
        skipBudget = (int)(combinedSkip >> 8);

        beatCount   = 0;
        currentBeat = 0;
        fireBeat(0);

        measureNumber++;
        if (measureNumber >= 4)
        {
            measureNumber = 0;
            applyMutations(combinedMutation);
        }

        return meterChanged;
    }

    // Call on a rising edge of Pulse In 1 (beat clock).
    void onBeatPulse()
    {
        beatCount++;
        currentBeat++;
        if (currentBeat < beatsPerMeasure)
            fireBeat(currentBeat);
    }

    // ------------------------------------------------------------------
    //  Utility: clamp a combined knob+CV value to the valid 0-4095 range
    // ------------------------------------------------------------------
    static int32_t clamp(int32_t v)
    {
        if (v < 0)    return 0;
        if (v > 4095) return 4095;
        return v;
    }
};
