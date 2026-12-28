#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <array>
#include <algorithm>

namespace vibe
{

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] = { 0, 0 }, z2[2] = { 0, 0 };

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.0; }

    void setLPF (double sr, double fc, double Q = 0.707)
    {
        fc = std::max (120.0, std::min (fc, sr * 0.45));
        const double w0 = 2.0 * 3.14159265358979323846 * fc / sr;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / (2.0 * Q);
        const double a0 = 1.0 + alpha;
        b0 = ((1.0 - cw) * 0.5) / a0;
        b1 = (1.0 - cw) / a0;
        b2 = ((1.0 - cw) * 0.5) / a0;
        a1 = (-2.0 * cw) / a0;
        a2 = (1.0 - alpha) / a0;
    }

    void setLowShelf (double sr, double fc, double dbGain)
    {
        if (std::fabs (dbGain) < 0.01) { b0 = 1; b1 = b2 = a1 = a2 = 0; return; }
        const double A = std::pow (10.0, dbGain / 40.0);
        const double w0 = 2.0 * 3.14159265358979323846 * fc / sr;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw * 0.5 * std::sqrt ((A + 1.0 / A) * (1.0 / 0.707 - 1.0) + 2.0);
        const double sqA = 2.0 * std::sqrt (A) * alpha;
        const double a0 = (A + 1.0) + (A - 1.0) * cw + sqA;
        b0 = (A * ((A + 1.0) - (A - 1.0) * cw + sqA)) / a0;
        b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cw)) / a0;
        b2 = (A * ((A + 1.0) - (A - 1.0) * cw - sqA)) / a0;
        a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cw)) / a0;
        a2 = ((A + 1.0) + (A - 1.0) * cw - sqA) / a0;
    }

    inline float tick (int ch, float in)
    {
        const double y = b0 * in + z1[ch];
        z1[ch] = b1 * in - a1 * y + z2[ch];
        z2[ch] = b2 * in - a2 * y;
        return (float) y;
    }
};

// Deterministic mapping from (activePads[16], randomnessPct 0..100) -> sliceMap[16] (0..15, or -1 if off).
// Locked strictly to the Randomness slider: stays fixed until you move the slider or toggle pads!
inline std::array<int, 16> computeSliceMapping (const std::array<bool, 16>& active, float randomnessPct)
{
    std::array<int, 16> mapping;
    std::vector<int> pool;
    pool.reserve (16);
    for (int i = 0; i < 16; ++i)
    {
        mapping[(size_t) i] = active[(size_t) i] ? i : -1;
        if (active[(size_t) i]) pool.push_back (i);
    }

    const int poolSz = (int) pool.size();
    const int notch = std::max (0, std::min (100, (int) std::lround (randomnessPct)));
    if (notch == 0 || poolSz <= 1)
        return mapping;

    // Deterministic PRNG seeded by fader notch so each fader position gives a repeatable musical arrangement
    uint32_t state = 0x51A7D11Au ^ ((uint32_t) notch * 2654435761u);
    auto nextRand = [&]() -> uint32_t
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    };

    // Build a shuffled permutation of the active pool
    std::vector<int> shuffled = pool;
    for (int i = poolSz - 1; i > 0; --i)
    {
        const int j = (int) (nextRand() % (uint32_t) (i + 1));
        std::swap (shuffled[(size_t) i], shuffled[(size_t) j]);
    }
    // At high randomness (>60%), allow occasional slice repeats (classic Dilla 3-15-3-8 stutter!)
    if (notch >= 60 && poolSz >= 3)
    {
        for (int i = 0; i < poolSz; ++i)
        {
            if ((nextRand() % 100u) < (uint32_t) ((notch - 50) / 2))
                shuffled[(size_t) i] = pool[(size_t) (nextRand() % (uint32_t) poolSz)];
        }
    }

    // How many of the active steps get rearranged? Scales smoothly from 1 step at 1% to all steps at 100%.
    const int numToSwap = std::max (1, (int) std::lround ((double) poolSz * (double) notch / 100.0));

    // Pick which active steps get swapped (deterministic order per notch)
    std::vector<int> order (poolSz);
    for (int i = 0; i < poolSz; ++i) order[(size_t) i] = i;
    for (int i = poolSz - 1; i > 0; --i)
    {
        const int j = (int) (nextRand() % (uint32_t) (i + 1));
        std::swap (order[(size_t) i], order[(size_t) j]);
    }

    for (int k = 0; k < numToSwap; ++k)
    {
        const int idxInPool = order[(size_t) k];
        const int stepIdx = pool[(size_t) idxInPool];
        int targetSlice = shuffled[(size_t) idxInPool];
        // Ensure at least a visible change if possible
        if (targetSlice == stepIdx && poolSz > 1)
            targetSlice = pool[(size_t) ((idxInPool + 1 + (int) (nextRand() % (uint32_t) (poolSz - 1))) % poolSz)];
        mapping[(size_t) stepIdx] = targetSlice;
    }
    return mapping;
}

class DillaChopperEngine
{
public:
    void prepare (double sampleRate)
    {
        sr = std::max (22050.0, sampleRate);
        // 24 seconds ring buffer comfortably covers 8+ bars even at 70 BPM (for 4-bar lookback mode!)
        ringSize = (int64_t) (sr * 24.0);
        ringL.assign ((size_t) ringSize, 0.0f);
        ringR.assign ((size_t) ringSize, 0.0f);
        // Dedicated 2-second dub delay buffer for tempo-synced analog feedback echoes
        dlySize = (int) (sr * 2.0) + 16;
        dlyL.assign ((size_t) dlySize, 0.0f);
        dlyR.assign ((size_t) dlySize, 0.0f);
        dlyLpA = (float) (1.0 - std::exp (-2.0 * 3.14159265358979323846 * 3400.0 / sr));
        dlyHpA = (float) (1.0 - std::exp (-2.0 * 3.14159265358979323846 * 180.0  / sr));
        xfadeLen   = std::max (32, (int) (sr * 0.003)); // 3ms click-free crossfade
        relSamples = std::max (32, (int) (sr * 0.006)); // 6ms choke fade-out
        reset();
    }

    void reset()
    {
        std::fill (ringL.begin(), ringL.end(), 0.0f);
        std::fill (ringR.begin(), ringR.end(), 0.0f);
        std::fill (dlyL.begin(), dlyL.end(), 0.0f);
        std::fill (dlyR.begin(), dlyR.end(), 0.0f);
        dlyW = 0;
        dlyLpL = dlyLpR = dlyHpL = dlyHpR = 0.0f;
        writePos = 0;
        totalWritten = 0;
        lastStep16 = -1;
        chopElapsed = 0;
        chopLength = 8000;
        chopMuted = false;
        xfadeRem = 0;
        prevOutL = prevOutR = 0.0f;
        holdL = holdR = 0.0f;
        srAcc = 0.0;
        lpf.reset();
        shelf.reset();
        lastWarmth = -1.0f;
    }

    // Processes stereo block in-place.
    // Returns current 16th-note step (0..15) and sets outChopFired=true if a rearranged/active chop triggered.
    int process (float* bufL, float* bufR, int numSamples,
                 const std::array<int, 16>& sliceMap,
                 int loopBars, // 1, 2, or 4
                 float swing01, float choke01, float warmth01, float feedback01,
                 double hostTempo, double hostBeat, bool isPlaying,
                 bool& outChopFired)
    {
        outChopFired = false;

        if (std::fabs (warmth01 - lastWarmth) > 0.002f)
        {
            shelf.setLowShelf (sr, 200.0, (double) warmth01 * 2.8);
            const double fc = 20000.0 * std::pow (9500.0 / 20000.0, (double) warmth01);
            lpf.setLPF (sr, fc, 0.707);
            lastWarmth = warmth01;
        }

        const double tempo = (hostTempo > 20.0 && hostTempo < 300.0) ? hostTempo : 87.0;
        const double spb = sr * 60.0 / tempo;
        const double beatsPerSample = 1.0 / spb;
        const double swingBeatOffset = (double) swing01 * 0.14; // up to ~24ms @ 87 BPM

        const float drive   = 1.0f + warmth01 * 1.45f;
        const float invTanh = 1.0f / std::tanh (drive);
        const float gritMix = warmth01 * 0.22f;

        const double loopBeats = (double) loopBars * 4.0;      // 4.0, 8.0, or 16.0 beats
        const double sliceSpacingBeats = loopBeats / 16.0;     // 0.25, 0.50, or 1.00 beats per slice
        // Dotted-eighth tempo-synced dub delay time (classic J Dilla / SP-404 bounce!)
        const int dlySamples = std::max (64, std::min (dlySize - 4, (int) std::llround (0.375 * spb)));
        const float dlySend = feedback01 * 0.44f;
        const float dlyFb   = feedback01 * 0.78f;

        int curStep16 = std::max (0, lastStep16);

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = bufL[i];
            const float inR = bufR[i];

            ringL[(size_t) writePos] = inL;
            ringR[(size_t) writePos] = inR;

            double curBeat = isPlaying ? (hostBeat + i * beatsPerSample) : (freeBeat + i * beatsPerSample);
            if (curBeat < 0.0) curBeat = 0.0;

            // Current position inside the 1-bar 16th-note grid (0..15) with Dilla swing
            const double beatInBar = std::fmod (curBeat, 4.0);
            const int pairIdx = (int) (beatInBar * 2.0); // 0..7
            const double posInPair = beatInBar - (pairIdx * 0.5);
            const double splitPoint = 0.25 + swingBeatOffset * 0.5;
            const int step16 = (pairIdx * 2 + (posInPair >= splitPoint ? 1 : 0)) % 16;
            curStep16 = step16;

            if (step16 != lastStep16)
            {
                lastStep16 = step16;
                const int targetSlice = sliceMap[(size_t) step16];

                xfadeL = prevOutL;
                xfadeR = prevOutR;
                xfadeRem = xfadeLen;
                chopElapsed = 0;

                if (targetSlice < 0)
                {
                    chopMuted = true;
                }
                else
                {
                    chopMuted = false;
                    // Choke knob trims the 16th-note slice tail (100% down to 32%)
                    const double gateFrac = 1.0 - (double) choke01 * 0.68;
                    chopLength = std::max ((int64_t) 64, (int64_t) std::llround (0.25 * spb * gateFrac));

                    // Compute exact lookback in beats from the live write head to targetSlice inside the loop!
                    const double curBeatInLoop = std::fmod (curBeat, loopBeats);
                    const double targetBeatInLoop = (double) targetSlice * sliceSpacingBeats;
                    double lookbackBeats = curBeatInLoop - targetBeatInLoop;
                    if (lookbackBeats < -0.001)
                        lookbackBeats += loopBeats; // Pull from the previous completed loop cycle!

                    int64_t delaySamples = (int64_t) std::llround (lookbackBeats * spb);
                    // Clamp safely within available recorded buffer
                    const int64_t maxAvail = std::min (ringSize - 64, totalWritten);
                    if (delaySamples > maxAvail && maxAvail > 0)
                        delaySamples = delaySamples % maxAvail;
                    if (delaySamples < 0) delaySamples = 0;

                    readAnchor = (writePos - delaySamples + ringSize) % ringSize;
                    if (targetSlice != step16)
                        outChopFired = true;
                }
            }

            float wL = 0.0f, wR = 0.0f;
            if (! chopMuted && chopElapsed < chopLength)
            {
                const int64_t rpos = (readAnchor + chopElapsed) % ringSize;
                wL = ringL[(size_t) rpos];
                wR = ringR[(size_t) rpos];

                const int64_t rem = chopLength - chopElapsed;
                if (rem < relSamples)
                {
                    const float env = (float) rem / (float) relSamples;
                    wL *= env;
                    wR *= env;
                }
            }
            chopElapsed++;

            if (xfadeRem > 0)
            {
                const float a = (float) xfadeRem / (float) xfadeLen;
                wL = wL * (1.0f - a) + xfadeL * a;
                wR = wR * (1.0f - a) + xfadeR * a;
                xfadeRem--;
            }
            prevOutL = wL;
            prevOutR = wR;

            if (warmth01 > 0.005f)
            {
                wL = shelf.tick (0, wL);
                wR = shelf.tick (1, wR);
                wL = lpf.tick (0, wL);
                wR = lpf.tick (1, wR);

                srAcc += 26040.0 / sr;
                if (srAcc >= 1.0)
                {
                    srAcc -= 1.0;
                    holdL = std::floor (wL * 512.0f + 0.5f) / 512.0f;
                    holdR = std::floor (wR * 512.0f + 0.5f) / 512.0f;
                }
                wL = wL * (1.0f - gritMix) + holdL * gritMix;
                wR = wR * (1.0f - gritMix) + holdR * gritMix;

                wL = std::tanh (wL * drive) * invTanh;
                wR = std::tanh (wR * drive) * invTanh;
            }

            // Tempo-synced warm analog dub delay feedback
            if (feedback01 > 0.002f)
            {
                const int rIdx = (dlyW - dlySamples + dlySize) % dlySize;
                const float tapL = dlyL[(size_t) rIdx];
                const float tapR = dlyR[(size_t) rIdx];

                // Warm analog tape LPF + HPF inside feedback loop
                dlyLpL += dlyLpA * (tapL - dlyLpL);
                dlyLpR += dlyLpA * (tapR - dlyLpR);
                dlyHpL += dlyHpA * (dlyLpL - dlyHpL);
                dlyHpR += dlyHpA * (dlyLpR - dlyHpR);
                const float filtL = std::tanh ((dlyLpL - dlyHpL) * 1.15f);
                const float filtR = std::tanh ((dlyLpR - dlyHpR) * 1.15f);

                // Subtle stereo ping-pong cross-bleed for wide analog dub space
                dlyL[(size_t) dlyW] = wL + (filtL * 0.78f + filtR * 0.22f) * dlyFb;
                dlyR[(size_t) dlyW] = wR + (filtR * 0.78f + filtL * 0.22f) * dlyFb;

                wL += filtL * dlySend;
                wR += filtR * dlySend;
            }
            else
            {
                dlyL[(size_t) dlyW] = 0.0f;
                dlyR[(size_t) dlyW] = 0.0f;
            }
            dlyW = (dlyW + 1) % dlySize;

            bufL[i] = wL;
            bufR[i] = wR;

            writePos = (writePos + 1) % ringSize;
            totalWritten++;
        }

        freeBeat += numSamples * beatsPerSample;
        return curStep16;
    }

private:
    double sr = 48000.0;
    std::vector<float> ringL, ringR;
    int64_t ringSize = 0, writePos = 0, totalWritten = 0;
    int lastStep16 = -1;
    int64_t readAnchor = 0, chopElapsed = 0, chopLength = 8000;
    bool chopMuted = false;
    float prevOutL = 0.0f, prevOutR = 0.0f;
    float xfadeL = 0.0f, xfadeR = 0.0f;
    int xfadeRem = 0, xfadeLen = 144, relSamples = 288;
    double freeBeat = 0.0;

    Biquad lpf, shelf;
    float lastWarmth = -1.0f;
    float holdL = 0.0f, holdR = 0.0f;
    double srAcc = 0.0;

    std::vector<float> dlyL, dlyR;
    int dlySize = 48000, dlyW = 0;
    float dlyLpA = 0.1f, dlyHpA = 0.01f;
    float dlyLpL = 0.0f, dlyLpR = 0.0f, dlyHpL = 0.0f, dlyHpR = 0.0f;
};

} // namespace vibe
