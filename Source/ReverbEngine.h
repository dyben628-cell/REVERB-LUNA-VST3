#pragma once
#include "ReverbAlgorithms.h"

namespace luna
{
struct Params
{
    int mode = 3;
    float mix = 0.3f, preDelayMs = 20.0f, decay = 2.5f, damping = 0.5f, tone = 0.5f;
    float width = 1.0f, size = 0.5f, diffusion = 0.7f, early = 0.5f, levelDb = 0.0f;
    float lowCut = 120.0f, highCut = 12000.0f, inLowCut = 80.0f, inHighCut = 16000.0f;
    float modulation = 0.3f, depth = 1.0f, tail = 1.0f, ducking = 0.0f;
    bool freeze = false, bypass = false, protect = true;
};

struct Levels { float in = 0, out = 0, wet = 0; bool clip = false; };

/** Motor sin dependencias de JUCE. process() no reserva memoria ni bloquea. */
class ReverbEngine
{
public:
    void prepare (double sampleRate);
    void reset();
    void setParams (const Params& p) { target = p; }
    Levels process (float* left, float* right, int numSamples);   // right == nullptr -> mono

private:
    struct Smooth { float v = 0, t = 0; float next (float c) { v += c * (t - v); return v; } };
    struct Svf
    {
        float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0;
        void set (float hz, float sr);
        float lp (float x);
        float hp (float x);
        void clear() { s1 = s2 = 0; }
    };
    struct Ch
    {
        DelayLine pre, er, late;
        Allpass diff[kDiffusers];
        Svf inHp, inLp, outHp, outLp;
        float toneState = 0, apX[80] {}, apY[80] {};
    };

    void updateTargets (bool snap);
    void clearTank();

    float sr = 48000.0f;
    Params target;
    Ch ch[2];
    DelayLine lines[kLines];
    float lp[kLines] {}, phase[kLines] {};
    Smooth len[kLines], gLo[kLines], gHi[kLines];
    Smooth preLen, mix, wetGain, width, size, diffusion, early, tail, depth, mod, duck,
           freeze, power, protect, inGain, tiltLo, tiltHi, lc, hc, ilc, ihc;
    int mode = 3;
    float modeFade = 1.0f, duckEnv = 0.0f, fast = 0.001f, slow = 0.0002f;
};
}
