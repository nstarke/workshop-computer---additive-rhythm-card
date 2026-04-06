/*
 * Additive Rhythm Generator
 * Music Thing Modular Workshop Computer
 *
 * Listens to a beat clock and a measure/bar clock. Counts how many beats
 * fall between each pair of measure pulses to detect the time signature.
 * That beat count is then decomposed into additive sub-groups of 2 or 3
 * beats each (Aksak style — e.g. 7 = [2,2,3], 5 = [2,3], 6 = [3,3]).
 * Four drum voices are then generated from the shape of those sub-groups:
 *
 *   Bass drum  — downbeat of every sub-group
 *   Snare      — upbeat (last beat) of every sub-group
 *   Hi-hat     — every beat
 *   Extra perc — middle beat of 3-beat sub-groups only
 *
 * Every four measures the patterns are mutated by randomly flipping,
 * dropping, or adding trigger points. The Main knob controls how many
 * mutations are applied (fully CCW = no change, fully CW = ~7 mutations).
 *
 * CONNECTIONS
 * -----------
 * Pulse In 1   →  Beat clock (every beat)
 * Pulse In 2   →  Measure/bar clock (downbeat of each bar)
 * Pulse Out 1  →  Bass drum
 * Pulse Out 2  →  Snare
 * CV Out 1     →  Hi-hat trigger (+6 V while firing)
 * CV Out 2     →  Extra percussion trigger (+6 V while firing)
 * Main knob    →  Mutation amount per 4-bar cycle
 * CV In 1      →  Adds to Main knob (bipolar, ±6 V sweeps full range)
 * Knob X       →  Skip count — how many hits are suppressed per measure
 *                 (CCW = 0 skipped, CW = up to 15 hits silenced)
 * CV In 2      →  Adds to Knob X (bipolar, ±6 V sweeps full range)
 *
 * LED DISPLAY
 * -----------
 * | 0  1 |   Bass drum  |  Snare
 * | 2  3 |   Hi-hat     |  Extra perc
 * | 4  5 |   Beat input |  Measure input
 */

#include "ComputerCard.h"
#include "rhythm_engine.h"

class AdditiveRhythm : public ComputerCard
{
    RhythmEngine engine;

public:
    AdditiveRhythm()
    {
        // Seed the engine RNG from the unique flash ID of this program card
        // so each physical card produces a different mutation sequence.
        uint64_t id  = UniqueCardID();
        uint32_t seed = (uint32_t)(id ^ (id >> 32));
        engine = RhythmEngine(seed);
    }

    // ProcessSample is called at 48 kHz in interrupt context.
    // It must complete within ~20 µs; all heavy logic lives in RhythmEngine.
    virtual void ProcessSample()
    {
        // ---- Measure trigger: Pulse In 2 (downbeat / bar reset) --------
        if (PulseIn2RisingEdge())
        {
            // Combine knob + CV, clamp to 0-4095, pass into the engine.
            int32_t mutation = RhythmEngine::clamp(KnobVal(Knob::Main) + CVIn1());
            int32_t skip     = RhythmEngine::clamp(KnobVal(Knob::X)    + CVIn2());
            engine.onMeasurePulse(mutation, skip);
        }

        // ---- Beat trigger: Pulse In 1 -----------------------------------
        if (PulseIn1RisingEdge())
            engine.onBeatPulse();

        // ---- Advance timers one sample ----------------------------------
        engine.tickTimers();

        // ---- Write outputs ----------------------------------------------
        PulseOut1(engine.timerBass  > 0);
        PulseOut2(engine.timerSnare > 0);
        CVOut1(engine.timerHihat > 0 ? 2047 : 0);
        CVOut2(engine.timerExtra > 0 ? 2047 : 0);

        // ---- LED feedback -----------------------------------------------
        //  | 0  1 |   Bass drum  |  Snare
        //  | 2  3 |   Hi-hat     |  Extra perc
        //  | 4  5 |   Beat input |  Measure input
        LedOn(0, engine.timerBass  > 0);
        LedOn(1, engine.timerSnare > 0);
        LedOn(2, engine.timerHihat > 0);
        LedOn(3, engine.timerExtra > 0);
        LedOn(4, PulseIn1());
        LedOn(5, PulseIn2());
    }
};

int main()
{
    AdditiveRhythm ar;
    ar.Run();
}
