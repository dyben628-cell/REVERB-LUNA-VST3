#include "ReverbEngine.h"
#include <algorithm>
#include <cmath>

namespace luna
{
namespace
{
    constexpr float kPi = 3.14159265358979f;
    float onePole (float seconds, float sr) { return 1.0f - std::exp (-1.0f / (seconds * sr)); }
    float safe (float x) { return std::isfinite (x) ? std::clamp (x, -16.0f, 16.0f) : 0.0f; }
    float softClip (float x)
    {
        const float a = std::fabs (x);
        if (a <= 0.9f) return x;
        return std::copysign (0.9f + 0.099f * std::tanh ((a - 0.9f) / 0.099f), x);
    }
    void hadamard (float* v)
    {
        for (int h = 1; h < kLines; h <<= 1)
            for (int i = 0; i < kLines; i += h << 1)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = v[j], b = v[j + h];
                    v[j] = a + b;
                    v[j + h] = a - b;
                }
        for (int i = 0; i < kLines; ++i) v[i] *= 0.353553390593f;
    }
    const float signL[kLines] = { 1,-1, 1,-1, 1,-1, 1,-1 };
    const float signR[kLines] = { 1, 1,-1,-1, 1, 1,-1,-1 };
}

void ReverbEngine::Svf::set (float hz, float rate)
{
    const float g = std::tan (kPi * std::min (hz, rate * 0.45f) / rate);
    const float k = 1.41421356f;
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}
float ReverbEngine::Svf::lp (float x)
{
    const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
    return v2;
}
float ReverbEngine::Svf::hp (float x)
{
    const float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
    return x - 1.41421356f * v1 - v2;
}

void ReverbEngine::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    const auto n = [this] (float ms) { return (int) (ms * 0.001f * sr) + 8; };
    for (auto& c : ch)
    {
        c.pre.prepare (n (1600));
        c.er.prepare (n (400));
        c.late.prepare (n (100));
        for (auto& d : c.diff) d.prepare (n (45));
    }
    for (auto& l : lines) l.prepare (n (320));
    fast = onePole (0.02f, sr);
    slow = onePole (0.12f, sr);
    reset();
}

void ReverbEngine::clearTank()
{
    for (auto& c : ch)
    {
        c.er.clear(); c.late.clear();
        for (auto& d : c.diff) d.clear();
        c.outHp.clear(); c.outLp.clear();
        c.toneState = 0;
        std::fill (std::begin (c.apX), std::end (c.apX), 0.0f);
        std::fill (std::begin (c.apY), std::end (c.apY), 0.0f);
    }
    for (int i = 0; i < kLines; ++i) { lines[i].clear(); lp[i] = 0; }
}

void ReverbEngine::reset()
{
    mode = std::clamp (target.mode, 0, kNumModes - 1);
    clearTank();
    for (auto& c : ch) { c.pre.clear(); c.inHp.clear(); c.inLp.clear(); }
    for (int i = 0; i < kLines; ++i) phase[i] = (float) i / kLines;
    modeFade = 1.0f;
    duckEnv = 0.0f;
    updateTargets (true);
}

void ReverbEngine::updateTargets (bool snap)
{
    const Params& p = target;
    const ModeSpec& m = getMode (mode);
    const float sizeScale = 0.5f + std::clamp (p.size, 0.0f, 1.0f);           // 0.5x .. 1.5x
    const float t60 = std::clamp (p.decay, 0.1f, 20.0f);
    const float t60Hi = t60 * (1.0f - 0.92f * std::clamp (p.damping, 0.0f, 1.0f));
    float meanG2 = 0.0f;

    for (int i = 0; i < kLines; ++i)
    {
        len[i].t = std::max (8.0f, m.lineMs[i] * sizeScale * 0.001f * sr);
        const float sec = len[i].t / sr;
        const float g = std::pow (10.0f, -3.0f * sec / t60);
        gLo[i].t = g;
        gHi[i].t = std::pow (10.0f, -3.0f * sec / std::max (0.05f, t60Hi));
        meanG2 += g * g / kLines;
    }
    // Compensa la energía: decays largos no deben sonar mucho más fuertes
    inGain.t = std::max (0.12f, std::sqrt (1.0f - meanG2));

    preLen.t    = std::clamp (p.preDelayMs, 0.0f, 1500.0f) * 0.001f * sr + 1.0f;
    mix.t       = std::clamp (p.mix, 0.0f, 1.0f);
    wetGain.t   = p.levelDb <= -59.9f ? 0.0f : std::pow (10.0f, p.levelDb / 20.0f);
    width.t     = std::clamp (p.width, 0.0f, 2.0f);
    size.t      = sizeScale;
    diffusion.t = std::clamp (p.diffusion, 0.0f, 1.0f);
    early.t     = std::clamp (p.early, 0.0f, 1.0f);
    tail.t      = std::clamp (p.tail, 0.0f, 1.0f);
    depth.t     = std::clamp (p.depth, 0.0f, 1.0f);
    mod.t       = std::clamp (p.modulation, 0.0f, 1.0f);
    duck.t      = std::clamp (p.ducking, 0.0f, 1.0f);
    freeze.t    = p.freeze ? 1.0f : 0.0f;
    power.t     = p.bypass ? 0.0f : 1.0f;
    protect.t   = p.protect ? 1.0f : 0.0f;
    const float tilt = (std::clamp (p.tone, 0.0f, 1.0f) - 0.5f) * 12.0f;      // ±6 dB
    tiltHi.t = std::pow (10.0f, tilt / 20.0f);
    tiltLo.t = std::pow (10.0f, -tilt / 20.0f);
    lc.t = p.lowCut; hc.t = p.highCut; ilc.t = p.inLowCut; ihc.t = p.inHighCut;

    if (snap)
    {
        for (int i = 0; i < kLines; ++i) { len[i].v = len[i].t; gLo[i].v = gLo[i].t; gHi[i].v = gHi[i].t; }
        for (Smooth* s : { &preLen, &mix, &wetGain, &width, &size, &diffusion, &early, &tail, &depth, &mod, &duck,
                           &freeze, &power, &protect, &inGain, &tiltLo, &tiltHi, &lc, &hc, &ilc, &ihc })
            s->v = s->t;
    }
}

Levels ReverbEngine::process (float* left, float* right, int numSamples)
{
    Levels lv;
    const bool mono = right == nullptr;
    updateTargets (false);
    const float fadeStep = 1.0f / (0.03f * sr);

    for (int start = 0; start < numSamples; start += 32)
    {
        const int end = std::min (numSamples, start + 32);
        const bool changing = std::clamp (target.mode, 0, kNumModes - 1) != mode;
        if (changing && modeFade <= 0.0f)
        {
            mode = std::clamp (target.mode, 0, kNumModes - 1);
            clearTank();
            updateTargets (false);
            for (int i = 0; i < kLines; ++i) { len[i].v = len[i].t; gLo[i].v = gLo[i].t; gHi[i].v = gHi[i].t; }
        }
        const ModeSpec& m = getMode (mode);
        const bool fadingOut = std::clamp (target.mode, 0, kNumModes - 1) != mode;

        // Coeficientes de filtros: se actualizan cada 32 muestras
        const float blockC = 1.0f - std::pow (1.0f - fast, (float) (end - start));
        lc.next (blockC); hc.next (blockC); ilc.next (blockC); ihc.next (blockC);
        for (auto& c : ch)
        {
            c.inHp.set (ilc.v, sr);  c.inLp.set (ihc.v, sr);
            c.outHp.set (lc.v, sr);  c.outLp.set (hc.v, sr);
        }
        const float dampC = 1.0f - std::exp (-2.0f * kPi * m.dampHz / sr);
        const float toneC = 1.0f - std::exp (-2.0f * kPi * 1000.0f / sr);
        const float modSamples = m.modMs * 0.001f * sr;
        const float lateD = m.lateDelayMs * 0.001f * sr + 1.0f;

        for (int s = start; s < end; ++s)
        {
            const float dryL = safe (left[s]);
            const float dryR = mono ? dryL : safe (right[s]);
            const float peakIn = std::max (std::fabs (dryL), std::fabs (dryR));
            lv.in = std::max (lv.in, peakIn);

            modeFade = std::clamp (modeFade + (fadingOut ? -fadeStep : fadeStep), 0.0f, 1.0f);
            const float frz = freeze.next (fast);
            const float diffG = 0.75f * diffusion.next (fast);
            const float szv = size.next (slow);
            const float pre = preLen.next (slow);
            const float erAmt = early.next (fast), tailAmt = tail.next (fast), dep = depth.next (fast);
            const float modAmt = mod.next (fast), ig = inGain.next (fast);

            float diffOut[2], erOut[2];
            const float dry[2] = { dryL, dryR };
            for (int c = 0; c < 2; ++c)
            {
                Ch& st = ch[c];
                st.pre.push (st.inLp.lp (st.inHp.hp (dry[c])));
                const float x = pre < 3.0f ? st.pre.read (1) : st.pre.readFrac (pre);

                st.er.push (x);
                float e = 0.0f;
                for (int t = 0; t < kTaps; ++t)
                {
                    const float ms = m.erMs[t] * szv * (c == 0 ? 1.0f : 1.0f + 0.07f * (float) ((t % 3) + 1));
                    const float g = (t & 1 ? -1.0f : 1.0f) * (0.5f - 0.05f * (float) t);
                    e += g * st.er.readFrac (std::max (2.0f, ms * 0.001f * sr));
                }
                erOut[c] = e * m.erGain;

                st.late.push (x);
                float y = st.late.read ((int) lateD);
                for (int d = 0; d < kDiffusers; ++d)
                {
                    const float ms = m.diffMs[d] * (c == 0 ? 1.0f : 1.13f);
                    y = st.diff[d].process (y, std::max (1, (int) (ms * 0.001f * sr)), diffG);
                }
                // Dispersión tipo muelle (chirrido característico)
                for (int k = 0; k < m.dispersionStages; ++k)
                {
                    const float a = 0.62f;
                    const float o = a * y + st.apX[k] - a * st.apY[k];
                    st.apX[k] = y; st.apY[k] = o;
                    y = o;
                }
                diffOut[c] = y;
            }

            float v[kLines], outL = 0.0f, outR = 0.0f;
            for (int i = 0; i < kLines; ++i)
            {
                phase[i] += m.modRateHz * (1.0f + 0.13f * (float) i) / sr;
                if (phase[i] >= 1.0f) phase[i] -= 1.0f;
                const float tri = 4.0f * std::fabs (phase[i] - 0.5f) - 1.0f;
                float d = len[i].next (slow) + tri * modSamples * modAmt;
                d += frz * (std::round (len[i].v) - d);          // congelado: retardo entero, sin pérdidas
                const float x = lines[i].readFrac (std::max (3.0f, d));
                outL += signL[i] * x;
                outR += signR[i] * x;

                const float gl = gLo[i].next (fast), gh = gHi[i].next (fast);
                lp[i] += dampC * (x - lp[i]);
                const float damped = gh * x + (gl - gh) * lp[i];
                v[i] = damped + frz * (x - damped);
            }
            hadamard (v);
            const float feed = ig * (1.0f - frz) * 0.5f;
            for (int i = 0; i < kLines; ++i)
                lines[i].push (v[i] + feed * (diffOut[i & 1] * (i < 4 ? 1.0f : -1.0f)));

            const float centre = 0.5f * (outL + outR);
            outL = centre + dep * (outL - centre);
            outR = centre + dep * (outR - centre);

            const float lateK = 0.7f * m.lateGain * tailAmt;
            float wet[2] = { outL * lateK + erOut[0] * erAmt, outR * lateK + erOut[1] * erAmt };

            const float tl = tiltLo.next (fast), th = tiltHi.next (fast);
            for (int c = 0; c < 2; ++c)
            {
                Ch& st = ch[c];
                float y = st.outLp.lp (st.outHp.hp (wet[c]));
                st.toneState += toneC * (y - st.toneState);
                wet[c] = st.toneState * tl + (y - st.toneState) * th;
            }

            const float w = width.next (fast);
            const float mid = 0.5f * (wet[0] + wet[1]), side = 0.5f * (wet[0] - wet[1]) * w;

            duckEnv += (peakIn > duckEnv ? onePole (0.005f, sr) : onePole (0.3f, sr)) * (peakIn - duckEnv);
            const float over = std::clamp ((20.0f * std::log10 (duckEnv + 1.0e-6f) + 40.0f) / 30.0f, 0.0f, 1.0f);
            const float wg = wetGain.next (fast) * (1.0f - 0.85f * duck.next (fast) * over) * modeFade;
            const float wl = (mid + side) * wg, wr = (mid - side) * wg;

            const float mx = mix.next (fast), pw = power.next (fast), pr = protect.next (fast);
            const float dg = std::cos (mx * kPi * 0.5f), wm = std::sin (mx * kPi * 0.5f);
            float o[2] = { dryL * dg + wl * wm, dryR * dg + wr * wm };
            if (mono) o[0] = dryL * dg + mid * wg * wm;

            for (int c = 0; c < 2; ++c)
            {
                o[c] += pr * (softClip (o[c]) - o[c]);
                if (pw < 0.999999f) o[c] = dry[c] + pw * (o[c] - dry[c]);
                if (pw < 1.0e-5f) o[c] = dry[c];
            }

            left[s] = o[0];
            if (! mono) right[s] = o[1];
            const float peakOut = mono ? std::fabs (o[0]) : std::max (std::fabs (o[0]), std::fabs (o[1]));
            lv.out = std::max (lv.out, peakOut);
            lv.wet = std::max (lv.wet, std::max (std::fabs (wl), std::fabs (wr)) * wm * pw);
            if (peakOut >= 0.989f) lv.clip = true;
        }
    }
    return lv;
}
}
