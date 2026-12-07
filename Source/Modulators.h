#pragma once
#include <cmath>
#include <random>
#include <algorithm>

//==============================================================================
//  Block-rate modulators. REAPER applies parameter links once per audio block,
//  so computing the modulators per block is all that's needed (the envelope
//  follower is the exception: it tracks the audio sample by sample).
//==============================================================================
namespace mods
{
    constexpr double kPi = 3.14159265358979323846;

    enum Type { off = 0, lfo, adsr, follower };

    enum Shape { sine = 0, triangle, sawUp, sawDown, square, randomStep, randomSmooth, numShapes };
    enum Retrig { free = 0, onPlay, onNote };

    inline const char* divisionNames[] = { "8 bars", "4 bars", "2 bars", "1 bar", "1/2 dotted", "1/2", "1/2 triplet",
                                           "1/4 dotted", "1/4", "1/4 triplet", "1/8 dotted", "1/8", "1/8 triplet",
                                           "1/16 dotted", "1/16", "1/16 triplet", "1/32" };
    inline const double divisionBeats[] = { 32.0, 16.0, 8.0, 4.0, 3.0, 2.0, 4.0 / 3.0, 1.5, 1.0, 2.0 / 3.0,
                                            0.75, 0.5, 1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0, 0.125 };
    constexpr int numDivisions = 17;
    constexpr int defaultDivision = 8;   // 1/4

    // ADSR trigger: MIDI note, or retrigger every N beats
    inline const char* envTriggerNames[] = { "MIDI notes", "Every 1/16", "Every 1/8", "Every 1/4", "Every 1/2", "Every bar", "Every 2 bars" };
    inline const double envTriggerBeats[] = { 0.0, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0 };
    constexpr int numEnvTriggers = 7;

    struct Transport
    {
        double sampleRate = 48000.0, bpm = 120.0, ppq = 0.0;
        bool playing = false, hasPpq = false, playStarted = false;
        int numSamples = 0;
        bool noteOn = false;       // a note-on arrived this block
        bool notesHeld = false;    // at least one note held at the end of the block
    };

    inline double frac (double x) { return x - std::floor (x); }

    //==========================================================================
    struct LFO
    {
        int shape = sine, retrig = onPlay, division = defaultDivision;
        bool sync = true;
        double rateHz = 1.0, phaseOffset = 0.0, smooth = 0.0;

        double unwrapped = 0.0;      // running position in cycles (no offset)
        long long lastCycle = -1;
        double rndPrev = 0.5, rndCur = 0.5, smoothed = 0.0;
        bool first = true;
        std::minstd_rand rng { 12345 };

        void reset() { unwrapped = 0.0; lastCycle = -1; first = true; }

        double nextRandom() { return std::uniform_real_distribution<double> (0.0, 1.0) (rng); }

        // returns 0..1
        double process (const Transport& t)
        {
            const double beatsPerCycle = divisionBeats[std::clamp (division, 0, numDivisions - 1)];
            const double cyclesPerSecond = sync ? (t.bpm / 60.0) / beatsPerCycle : rateHz;
            const double dt = t.numSamples / t.sampleRate;

            if (retrig == onNote && t.noteOn)
                unwrapped = std::floor (unwrapped) + 1.0;        // restart the cycle (new random value too)
            else if (sync && retrig == onPlay && t.playing && t.hasPpq)
                unwrapped = t.ppq / beatsPerCycle;               // locked to the song position
            else if (retrig == onPlay && t.playStarted)
                unwrapped = std::floor (unwrapped) + 1.0;
            else
                unwrapped += cyclesPerSecond * dt;

            const double pos = unwrapped + phaseOffset;
            const long long cycle = (long long) std::floor (pos);
            const double p = frac (pos);

            if (cycle != lastCycle)
            {
                rndPrev = rndCur;
                rndCur = nextRandom();
                lastCycle = cycle;
            }

            double v = 0.0;
            switch (shape)
            {
                case sine:         v = 0.5 - 0.5 * std::cos (2.0 * kPi * p); break;
                case triangle:     v = p < 0.5 ? 2.0 * p : 2.0 - 2.0 * p; break;
                case sawUp:        v = p; break;
                case sawDown:      v = 1.0 - p; break;
                case square:       v = p < 0.5 ? 1.0 : 0.0; break;
                case randomStep:   v = rndCur; break;
                default:           v = rndPrev + (rndCur - rndPrev) * (0.5 - 0.5 * std::cos (kPi * p)); break;
            }

            // smoothing: one-pole low-pass whose time scales with the cycle length
            if (smooth > 0.001 && ! first)
            {
                const double period = 1.0 / std::max (0.001, cyclesPerSecond);
                const double tau = smooth * smooth * 0.2 * period;
                const double a = std::exp (-dt / std::max (1.0e-4, tau));
                smoothed = a * smoothed + (1.0 - a) * v;
            }
            else
                smoothed = v;

            first = false;
            return smoothed;
        }
    };

    //==========================================================================
    struct ADSR
    {
        int trigger = 0;                       // index into envTriggerBeats
        double attackMs = 5.0, decayMs = 250.0, sustain = 0.6, releaseMs = 300.0;

        enum Stage { idle, attack, decay, hold, release } stage = idle;
        double level = 0.0, releaseFrom = 0.0, freeBeats = 0.0;
        long long lastStep = -1;
        bool gate = false;

        void reset() { stage = idle; level = 0.0; lastStep = -1; gate = false; freeBeats = 0.0; }

        void noteOn()  { stage = attack; gate = true; }
        void noteOff() { if (stage != idle && stage != release) { stage = release; releaseFrom = level; } gate = false; }

        double process (const Transport& t)
        {
            const double dt = t.numSamples / t.sampleRate;

            if (trigger == 0)
            {
                if (t.noteOn) noteOn();
                if (! t.notesHeld && gate) noteOff();
            }
            else
            {
                const double step = envTriggerBeats[std::clamp (trigger, 1, numEnvTriggers - 1)];
                double beats;
                if (t.playing && t.hasPpq) beats = t.ppq;
                else { freeBeats += (t.bpm / 60.0) * dt; beats = freeBeats; }

                const long long idx = (long long) std::floor (beats / step);
                if (idx != lastStep) { lastStep = idx; noteOn(); }
                const bool firstHalf = frac (beats / step) < 0.5;   // gate is open for half of each step
                if (! firstHalf && gate) noteOff();
            }

            switch (stage)
            {
                case attack:
                    level += dt / std::max (0.0001, attackMs * 0.001);
                    if (level >= 1.0) { level = 1.0; stage = decay; }
                    break;
                case decay:
                    level -= (1.0 - sustain) * dt / std::max (0.001, decayMs * 0.001);
                    if (level <= sustain) { level = sustain; stage = hold; }
                    break;
                case hold:
                    level = sustain;
                    break;
                case release:
                    level -= std::max (0.0001, releaseFrom) * dt / std::max (0.001, releaseMs * 0.001);
                    if (level <= 0.0) { level = 0.0; stage = idle; }
                    break;
                case idle:
                default:
                    level = 0.0;
                    break;
            }
            return std::clamp (level, 0.0, 1.0);
        }
    };

    //==========================================================================
    struct Follower
    {
        bool sidechain = false;
        double attackMs = 10.0, releaseMs = 200.0, gainDb = 0.0;
        double env = 0.0, ca = 0.0, cr = 0.0;

        void reset() { env = 0.0; }

        void prepare (double sampleRate)
        {
            ca = std::exp (-1.0 / (std::max (0.05, attackMs) * 0.001 * sampleRate));
            cr = std::exp (-1.0 / (std::max (1.0, releaseMs) * 0.001 * sampleRate));
        }

        inline void tick (float x)
        {
            const double a = x > env ? ca : cr;
            env = a * env + (1.0 - a) * x;
        }

        double value() const
        {
            const double db = 20.0 * std::log10 (env + 1.0e-7) + gainDb;
            return std::clamp ((db + 60.0) / 60.0, 0.0, 1.0);
        }
    };

    //==========================================================================
    // Per-target response curve. c in -1..1: > 0 moves more at the start, < 0 more at the end.
    inline double applyCurve (double x, double c)
    {
        x = std::clamp (x, 0.0, 1.0);
        if (std::abs (c) < 0.001) return x;
        const double e = c > 0 ? 1.0 / (1.0 + 4.0 * c) : 1.0 + 4.0 * (-c);
        return std::pow (x, e);
    }
}
