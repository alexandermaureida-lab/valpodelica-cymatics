#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <atomic>
#include "Styles.h"

// =====================================================================================
//  VALPODELICA · CYMATICS — motor DSP
//  Voz: supersaw (hasta 7 sierras con deriva analógica) + oscilador morph + pila de
//  intervalos + sub + capa shimmer (+12) + aire  →  filtro SVF estéreo con LFO giratorio.
//  Global: arpegiador con escalas · ensemble · phaser · eco ping-pong dub · reverb FDN
//  con shimmer (octavador en la realimentación) · ancho M/S · limitador suave.
// =====================================================================================

namespace cymatics
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;
constexpr int   kMaxVoices = 12;
constexpr int   kMaxSaws   = 7;
constexpr int   kCtrl      = 32;     // muestras por tick de control

struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed = 0x9E3779B9u) : s (seed ? seed : 1u) {}
    inline uint32_t u()   { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    inline float    uni() { return (float) (u() >> 8) * (1.0f / 16777216.0f); }
    inline float    bi()  { return uni() * 2.0f - 1.0f; }
};

inline float mtof (float n)               { return 440.0f * std::exp2 ((n - 69.0f) * (1.0f / 12.0f)); }
inline float clampf (float x, float a, float b) { return std::min (b, std::max (a, x)); }
inline float fastTanh (float x)
{
    x = clampf (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt;            return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
inline float wrap01 (float x) { return x - std::floor (x); }

// oscilador morph continuo: 0 seno · 1 triángulo · 2 sierra · 3 pulso
inline float morphOsc (float ph, float dt, float shape, float pw)
{
    auto wave = [&] (int w) -> float
    {
        switch (w)
        {
            case 0:  return std::sin (kTwoPi * ph);
            case 1:  return 4.0f * std::fabs (ph - 0.5f) - 1.0f;
            case 2:  return 2.0f * ph - 1.0f - polyBlep (ph, dt);
            default:
            {
                float s1 = 2.0f * ph - 1.0f - polyBlep (ph, dt);
                float p2 = wrap01 (ph + pw);
                float s2 = 2.0f * p2 - 1.0f - polyBlep (p2, dt);
                return 0.8f * (s1 - s2);
            }
        }
    };
    shape = clampf (shape, 0.0f, 3.0f);
    const int   a = std::min (2, (int) shape);
    const float f = shape - (float) a;
    if (f < 0.001f) return wave (a);
    if (f > 0.999f) return wave (a + 1);
    return wave (a) * (1.0f - f) + wave (a + 1) * f;
}

// ---------------------------------------------------------------- piezas
struct Env
{
    enum State { Idle, Attack, Decay, Release };
    State st = Idle;
    float v = 0, aInc = 0.001f, dCoef = 0.999f, sus = 1, rCoef = 0.999f;

    void set (float a, float d, float s, float r, float fs)
    {
        aInc  = 1.0f / std::max (1.0f, a * fs);
        dCoef = std::exp (-4.6f / std::max (1.0f, d * fs));
        sus   = s;
        rCoef = std::exp (-4.6f / std::max (1.0f, r * fs));
    }
    void gate (bool on) { if (on) st = Attack; else if (st != Idle) st = Release; }
    inline float next()
    {
        switch (st)
        {
            case Attack:  v += aInc; if (v >= 1.0f) { v = 1.0f; st = Decay; } break;
            case Decay:   v = sus + (v - sus) * dCoef; break;
            case Release: v *= rCoef; if (v < 1.0e-4f) { v = 0; st = Idle; } break;
            case Idle:
            default: break;
        }
        return v;
    }
};

struct SVF    // TPT state-variable
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    inline void process (float x, float g, float k, float& lp, float& bp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1;
    }
};

struct DelayBuf
{
    std::vector<float> b; int mask = 0, w = 0;
    void prepare (int minSize)
    {
        int n = 1; while (n < minSize) n <<= 1;
        b.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
    }
    void clear()                   { std::fill (b.begin(), b.end(), 0.0f); }
    inline void push (float x)     { b[(size_t) w] = x; w = (w + 1) & mask; }
    inline float read (float d) const   // d muestras atrás del último escrito (d >= 1)
    {
        float pos = (float) w - d;
        int   i0  = (int) std::floor (pos);
        float fr  = pos - (float) i0;
        float a = b[(size_t) (i0 & mask)], c = b[(size_t) ((i0 + 1) & mask)];
        return a + (c - a) * fr;
    }
};

// ---------------------------------------------------------------- FX
struct Ensemble
{
    DelayBuf l, r; float fs = 48000, p1 = 0, p2 = 0;
    void prepare (float sr) { fs = sr; l.prepare ((int) (sr * 0.05f)); r.prepare ((int) (sr * 0.05f)); }
    void clear() { l.clear(); r.clear(); }
    inline void process (float& L, float& R, float mix)
    {
        l.push (L); r.push (R);
        float wl = 0, wr = 0;
        for (int t = 0; t < 3; ++t)
        {
            const float o = (float) t / 3.0f;
            const float dl = (0.010f + 0.0028f * std::sin (kTwoPi * (p1 + o)) + 0.0004f * std::sin (kTwoPi * (p2 + o))) * fs;
            const float dr = (0.010f + 0.0028f * std::sin (kTwoPi * (p1 + o + 0.1667f)) + 0.0004f * std::sin (kTwoPi * (p2 + o + 0.1667f))) * fs;
            wl += l.read (dl); wr += r.read (dr);
        }
        p1 = wrap01 (p1 + 0.55f / fs); p2 = wrap01 (p2 + 5.8f / fs);
        L = L * (1.0f - 0.45f * mix) + wl * 0.36f * mix;
        R = R * (1.0f - 0.45f * mix) + wr * 0.36f * mix;
    }
};

struct Phaser
{
    float zl[6] {}, zr[6] {}, fbL = 0, fbR = 0, ph = 0, fs = 48000, aL = 0, aR = 0; int cnt = 0;
    void prepare (float sr) { fs = sr; clear(); }
    void clear() { std::fill (zl, zl + 6, 0.0f); std::fill (zr, zr + 6, 0.0f); fbL = fbR = 0; }
    static float coef (float f, float fs) { const float t = std::tan (kPi * f / fs); return (t - 1.0f) / (t + 1.0f); }
    inline void process (float& L, float& R, float mix, float rate)
    {
        ph = wrap01 (ph + rate / fs);
        if (--cnt <= 0)
        {
            cnt = 16;
            const float mL = 0.5f + 0.5f * std::sin (kTwoPi * ph);
            const float mR = 0.5f + 0.5f * std::sin (kTwoPi * (ph + 0.25f));
            aL = coef (160.0f * std::exp2 (mL * 4.3f), fs);
            aR = coef (160.0f * std::exp2 (mR * 4.3f), fs);
        }
        float xl = L + fbL * 0.62f, xr = R + fbR * 0.62f;
        for (int s = 0; s < 6; ++s)
        {
            float yl = aL * xl + zl[s]; zl[s] = xl - aL * yl; xl = yl;
            float yr = aR * xr + zr[s]; zr[s] = xr - aR * yr; xr = yr;
        }
        fbL = fastTanh (xl); fbR = fastTanh (xr);
        L = L * (1.0f - 0.5f * mix) + xl * 0.5f * mix;
        R = R * (1.0f - 0.5f * mix) + xr * 0.5f * mix;
    }
};

struct Echo   // ping-pong dub con cinta
{
    DelayBuf l, r; float fs = 48000, lpL = 0, lpR = 0, hpL = 0, hpR = 0, wph = 0, tL = 1000, tR = 1000;
    float maxT = 1000;
    void prepare (float sr) { fs = sr; maxT = sr * 2.4f; l.prepare ((int) (sr * 2.6f)); r.prepare ((int) (sr * 2.6f)); }
    void clear() { l.clear(); r.clear(); lpL = lpR = hpL = hpR = 0; }
    inline void process (float& L, float& R, float mix, float fb, float timeS, float dark)
    {
        const float target = clampf (timeS * fs, 64.0f, maxT);
        tL += (target - tL) * 0.0005f; tR += (target - tR) * 0.0005f;
        wph = wrap01 (wph + 0.33f / fs);
        const float wow = (0.0007f * std::sin (kTwoPi * wph)) * fs;
        const float dl = l.read (tL + wow + 2.0f), dr = r.read (tR - wow + 2.0f);
        const float dc = 1.0f - std::exp (-kTwoPi * dark / fs);
        const float hc = 1.0f - std::exp (-kTwoPi * 140.0f / fs);
        float inL = (L + R) * 0.5f + dr * fb;
        float inR = dl * fb;
        lpL += (inL - lpL) * dc; lpR += (inR - lpR) * dc;
        hpL += (lpL - hpL) * hc; hpR += (lpR - hpR) * hc;
        l.push (fastTanh (lpL - hpL)); r.push (fastTanh (lpR - hpR));
        L += dl * mix; R += dr * mix;
    }
};

struct Octaver   // pitch shifter +12 con dos cabezales y ventana Hann
{
    DelayBuf b; float ph = 0; float W = 2048;
    void prepare (float sr) { W = std::round (sr * 0.045f); b.prepare ((int) W + 16); }
    void clear() { b.clear(); }
    inline float process (float x)
    {
        b.push (x);
        ph -= 1.0f / W; if (ph < 0.0f) ph += 1.0f;
        const float p2 = wrap01 (ph + 0.5f);
        const float s1 = std::sin (kPi * ph), s2 = std::sin (kPi * p2);
        return b.read (ph * W + 2.0f) * s1 * s1 + b.read (p2 * W + 2.0f) * s2 * s2;
    }
};

struct Reverb   // FDN de 8 líneas, modulada, con shimmer
{
    static constexpr int N = 8;
    DelayBuf line[N]; float len[N] {}, g[N] {}, lp[N] {}, mph[N] {};
    DelayBuf ap[4]; float apLen[4] {};
    Octaver oct; float shim = 0, shimLp = 0, fs = 48000, damp = 0.3f;

    void prepare (float sr)
    {
        fs = sr;
        const float base[N] = { 1031, 1327, 1523, 1871, 2053, 2381, 2713, 3089 };
        for (int i = 0; i < N; ++i)
        {
            len[i] = base[i] * sr / 48000.0f * 1.25f;
            line[i].prepare ((int) len[i] + 64);
            mph[i] = (float) i / N;
        }
        const float apb[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) { apLen[i] = apb[i] * sr / 48000.0f; ap[i].prepare ((int) apLen[i] + 8); }
        oct.prepare (sr);
        setDecay (4.0f, 6000.0f);
    }
    void clear() { for (auto& d : line) d.clear(); for (auto& a : ap) a.clear(); oct.clear(); std::fill (lp, lp + N, 0.0f); shim = shimLp = 0; }
    void setDecay (float t60, float dampHz)
    {
        for (int i = 0; i < N; ++i) g[i] = std::pow (10.0f, -3.0f * len[i] / (t60 * fs));
        damp = 1.0f - std::exp (-kTwoPi * dampHz / fs);
    }
    inline void process (float& L, float& R, float mix, float shimmer)
    {
        float in = fastTanh ((L + R) * 0.35f + shim * shimmer);
        for (int i = 0; i < 4; ++i)   // difusión de entrada
        {
            const float d = ap[i].read (apLen[i]);
            const float v = in + 0.6f * d;
            ap[i].push (v);
            in = d - 0.6f * v;
        }
        float o[N]; float sum = 0;
        for (int i = 0; i < N; ++i)
        {
            mph[i] = wrap01 (mph[i] + (0.11f + 0.03f * i) / fs);
            float x = line[i].read (len[i] + 7.0f * std::sin (kTwoPi * mph[i]) + 8.0f);
            lp[i] += (x - lp[i]) * damp;
            o[i] = lp[i]; sum += o[i];
        }
        sum *= 2.0f / N;
        for (int i = 0; i < N; ++i)
            line[i].push ((o[i] - sum) * g[i] + in * ((i & 1) ? 0.5f : -0.5f));

        const float outL = (o[0] - o[2] + o[4] - o[6]) * 0.5f;
        const float outR = (o[1] - o[3] + o[5] - o[7]) * 0.5f;
        float s = oct.process ((outL + outR) * 0.5f);
        shimLp += (s - shimLp) * 0.35f;
        shim = shimLp;
        L = L * (1.0f - 0.3f * mix) + outL * mix;
        R = R * (1.0f - 0.3f * mix) + outR * mix;
    }
};

// ---------------------------------------------------------------- parámetros
struct Params
{
    int   style = 0;
    float tone = 0.5f, swirl = 0.5f, drift = 0.5f, bloom = 0.5f, shimmer = 0.3f, air = 0.2f;
    float res = 0.5f, phase = 0.3f, ensemble = 0.4f, width = 0.8f, echo = 0.35f, space = 0.6f;
    float volume = 0.75f, glide = 0.0f;
    bool  hold = false;
    int   arpMode = 0, arpRate = 3, arpOct = 2, scale = 0;
    double bpm = 120.0;
};

// ---------------------------------------------------------------- voz
struct Voice
{
    bool active = false, gate = false; int note = -1; float vel = 1; uint32_t age = 0;
    float curNote = 60, target = 60;
    float sawPh[kMaxSaws] {}, sawInc[kMaxSaws] {}, drift[kMaxSaws] {}, driftT[kMaxSaws] {};
    float gL[kMaxSaws] {}, gR[kMaxSaws] {};
    float mPh = 0, mInc = 0, sPh[2] {}, sInc[2] {}, subPh = 0, subInc = 0, shPh = 0, shInc = 0;
    float pink = 0, pw = 0.5f, pwmPh = 0;
    Env amp, fenv;
    SVF aL, bL, aR, bR;
    float gfL = 0.1f, gfR = 0.1f, k = 1.4f;
    Rng rng;
};

// ---------------------------------------------------------------- motor
class Engine
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        fs = (float) sampleRate;
        bufL.assign ((size_t) std::max (64, maxBlock), 0.0f);
        bufR.assign ((size_t) std::max (64, maxBlock), 0.0f);
        ens.prepare (fs); pha.prepare (fs); echo.prepare (fs); rev.prepare (fs);
        for (int i = 0; i < kMaxVoices; ++i) voices[i].rng = Rng (0xA5A5u + 7919u * (uint32_t) i);
        reset();
    }

    void reset()
    {
        for (auto& v : voices) { v.active = false; v.gate = false; v.amp = Env(); v.fenv = Env(); }
        ens.clear(); pha.clear(); echo.clear(); rev.clear();
        physical.clear(); latched.clear(); pedalHeld.clear(); seq.clear();
        arpVoiceNote = -1;
    }

    void setParams (const Params& np)
    {
        const bool holdChanged = (np.hold != P.hold);
        const bool arpChanged  = (np.arpMode != P.arpMode) || (np.arpOct != P.arpOct) || (np.scale != P.scale);
        const bool wasArp = P.arpMode != ArpOff;
        P = np;
        if (holdChanged && ! P.hold)
        {
            latched.clear();
            if (P.arpMode == ArpOff)
                for (auto& v : voices)
                    if (v.gate && ! contains (physical, v.note) && ! contains (pedalHeld, v.note)) releaseVoiceObj (v);
        }
        if (arpChanged)
        {
            if (wasArp && P.arpMode == ArpOff)
            {
                releaseAll();
                for (int n : sources()) startVoice (n, lastVel);
            }
            else if (! wasArp && P.arpMode != ArpOff)
                releaseAll();
        }
        if (arpChanged || holdChanged) rebuildArp();
    }

    void setModWheel (float m) { modWheel = m; }
    void setBend (float b)     { bend = b; }
    void setPedal (bool down)
    {
        pedal = down;
        if (! down)
        {
            for (int n : pedalHeld)
                if (! contains (physical, n) && ! P.hold && P.arpMode == ArpOff) releaseNote (n);
            pedalHeld.clear();
        }
    }

    void noteOn (int note, float vel)
    {
        if (P.hold && physical.empty())
        {
            latched.clear();
            if (P.arpMode == ArpOff) releaseAll();
        }
        addUnique (physical, note);
        if (P.hold) addUnique (latched, note);
        lastVel = vel;
        if (P.arpMode == ArpOff) startVoice (note, vel);
        else rebuildArp();
    }

    void noteOff (int note)
    {
        removeVal (physical, note);
        if (P.hold) return;
        if (P.arpMode == ArpOff)
        {
            if (pedal) { addUnique (pedalHeld, note); return; }
            releaseNote (note);
        }
        else rebuildArp();
    }

    void allNotesOff()
    {
        physical.clear(); latched.clear(); pedalHeld.clear();
        releaseAll(); rebuildArp();
    }

    void render (float* outL, float* outR, int n)
    {
        S = &kStyles[clampi (P.style, 0, kNumStyles - 1)];
        computeGlobals();

        int pos = 0;
        while (pos < n)
        {
            const int len = std::min (kCtrl, n - pos);
            controlTick (len);
            for (int s = 0; s < len; ++s)
            {
                if (P.arpMode != ArpOff) arpTick();
                float l = 0, r = 0;
                for (auto& v : voices) if (v.active) renderVoice (v, l, r);
                bufL[(size_t) (pos + s)] = l; bufR[(size_t) (pos + s)] = r;
            }
            pos += len;
        }

        // ---- cadena FX
        const float ensMix = P.ensemble, phMix = P.phase;
        const float echoMix = P.echo * 0.75f;
        const float echoFb  = clampf (S->delayFb * (0.45f + P.echo * 0.85f), 0.0f, 0.9f);
        const float echoT   = (float) (S->delayBeats * 60.0 / std::max (30.0, P.bpm));
        const float t60 = (1.2f + S->revSize * 7.0f) * (0.5f + P.space * 0.9f) + P.shimmer * 2.5f;
        rev.setDecay (t60, 1800.0f + (1.0f - S->revDamp) * 9000.0f);
        const float shimFb = P.shimmer * 0.42f;
        const float side = 0.3f + P.width * 1.1f;
        const float vol = P.volume * P.volume * 2.2f * kStyleGain[clampi (P.style, 0, kNumStyles - 1)];
        float peak = 0;

        for (int i = 0; i < n; ++i)
        {
            float l = bufL[(size_t) i], r = bufR[(size_t) i];
            sm.ens  += (ensMix  - sm.ens)  * 0.001f;
            sm.ph   += (phMix   - sm.ph)   * 0.001f;
            sm.echo += (echoMix - sm.echo) * 0.001f;
            sm.rev  += (P.space - sm.rev)  * 0.001f;
            ens.process (l, r, sm.ens);
            pha.process (l, r, sm.ph, S->phaserRate * (0.6f + P.swirl * 0.8f));
            echo.process (l, r, sm.echo, echoFb, echoT, S->delayDark);
            rev.process (l, r, sm.rev, shimFb);
            const float m = (l + r) * 0.5f, sd = (l - r) * 0.5f * side;
            l = fastTanh ((m + sd) * vol);
            r = fastTanh ((m - sd) * vol);
            outL[i] = l; outR[i] = r;
            peak = std::max (peak, std::max (std::fabs (l), std::fabs (r)));
            scope[(size_t) scopeW] = l + r; scopeW = (scopeW + 1) & (kScope - 1);
        }
        level.store (std::max (peak, level.load() * 0.85f));
        lfoView.store (lfoL);
        scopePos.store (scopeW);
    }

    // ---- visuales (lectura desde la UI; carreras benignas)
    static constexpr int kScope = 2048;
    float scope[kScope] {};
    std::atomic<int>   scopePos { 0 };
    std::atomic<float> level { 0.0f }, lfoView { 0.0f };
    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active ? 1 : 0; return c; }

private:
    float fs = 48000;
    Params P;
    const Style* S = &kStyles[0];
    Voice voices[kMaxVoices];
    std::vector<float> bufL, bufR;
    Ensemble ens; Phaser pha; Echo echo; Reverb rev;
    struct { float ens = 0, ph = 0, echo = 0, rev = 0; } sm;
    int scopeW = 0;
    uint32_t ageCounter = 0;
    float modWheel = 0, bend = 0, lastVel = 0.8f, lastNote = -1;
    bool pedal = false;

    // derivados globales
    float cutBase = 1000, lfoRate = 0.2f, lfoDepth = 1, detCents = 10, wander = 3, timeScale = 1;
    float shimLayer = 0, noiseLvl = 0, kRes = 1.4f, vibPh = 0;
    float lfoPh = 0, lfoL = 0, lfoR = 0, shL = 0, shR = 0, shTL = 0, shTR = 0, drA[2] {}, drB[2] {};
    Rng grng { 0xC0FFEEu };

    // arpegiador
    std::vector<int> physical, latched, pedalHeld, seq;
    int arpIdx = 0, arpVoiceNote = -1; double arpCount = 0, gateCount = 0;

    static int  clampi (int x, int a, int b) { return std::min (b, std::max (a, x)); }
    static bool contains (const std::vector<int>& v, int x) { return std::find (v.begin(), v.end(), x) != v.end(); }
    static void addUnique (std::vector<int>& v, int x) { if (! contains (v, x)) v.push_back (x); }
    static void removeVal (std::vector<int>& v, int x) { v.erase (std::remove (v.begin(), v.end(), x), v.end()); }

    std::vector<int> sources() const { return P.hold ? latched : physical; }

    void computeGlobals()
    {
        cutBase   = S->cutoff * std::exp2 ((P.tone - 0.5f) * 6.0f);
        lfoRate   = S->lfoRate * std::exp2 ((P.swirl - 0.5f) * 2.5f);
        lfoDepth  = S->lfoDepth * (P.swirl * 2.0f) + modWheel * 2.5f;
        detCents  = S->detune * P.drift * 2.0f;
        wander    = P.drift * P.drift * 16.0f;
        timeScale = std::exp2 ((P.bloom - 0.5f) * 4.0f);
        shimLayer = P.shimmer * 0.28f;
        noiseLvl  = S->noiseLevel + P.air * 0.35f;
        const float resV = clampf (S->res + (P.res - 0.5f) * 0.9f, 0.0f, 0.96f);
        kRes = 2.0f - 2.0f * resV;
    }

    float lfoShape (float ph, bool right)
    {
        switch (S->lfoShape)
        {
            case LfoSine: return std::sin (kTwoPi * ph);
            case LfoTri:  return 4.0f * std::fabs (ph - 0.5f) - 1.0f;
            case LfoSampleHold: return right ? shR : shL;
            default:
            {
                const float t = 0.5f - 0.5f * std::cos (kPi * lfoPh);
                return right ? drB[0] + (drB[1] - drB[0]) * t : drA[0] + (drA[1] - drA[0]) * t;
            }
        }
    }

    void controlTick (int len)
    {
        const float dt = (float) len / fs;
        lfoPh += lfoRate * dt;
        if (lfoPh >= 1.0f)
        {
            lfoPh -= std::floor (lfoPh);
            shTL = grng.bi(); shTR = grng.bi();
            drA[0] = drA[1]; drA[1] = grng.bi();
            drB[0] = drB[1]; drB[1] = grng.bi();
        }
        shL += (shTL - shL) * 0.35f; shR += (shTR - shR) * 0.35f;
        lfoL = lfoShape (lfoPh, false);
        lfoR = (S->lfoShape <= LfoTri) ? lfoShape (wrap01 (lfoPh + 0.25f), true) : lfoShape (lfoPh, true);
        vibPh = wrap01 (vibPh + 5.2f * dt);

        for (auto& v : voices) if (v.active) voiceControl (v, len);
    }

    void voiceControl (Voice& v, int len)
    {
        const float dt = (float) len / fs;
        const float ts = timeScale;
        float atk = S->attack * ts, fatk = S->fAttack * ts;
        if (P.arpMode != ArpOff)   // con arpegiador el ataque no puede ser más largo que el paso
        {
            const float step = (float) (kArpRateBeats[clampi (P.arpRate, 0, kNumArpRates - 1)] * 60.0 / std::max (30.0, P.bpm));
            atk = std::min (atk, step * 0.3f); fatk = std::min (fatk, step * 0.5f);
        }
        v.amp.set (atk, S->decay * ts, S->sustain, S->release * ts, fs);
        v.fenv.set (fatk, S->fDecay * ts, 0.0f, S->release * ts, fs);

        if (P.glide > 0.001f)
        {
            const float c = std::exp (-dt / (P.glide * P.glide * 1.2f + 1.0e-4f));
            v.curNote = v.target + (v.curNote - v.target) * c;
        }
        else v.curNote = v.target;

        const float vib  = S->vibrato * std::sin (kTwoPi * vibPh) * 0.01f;
        const float semi = v.curNote + bend * 2.0f + vib;
        const int   nv   = clampi (S->sawVoices, 1, kMaxSaws);
        const float spread = std::min (1.0f, P.width);
        for (int i = 0; i < nv; ++i)
        {
            if (v.rng.uni() < dt * 0.8f) v.driftT[i] = v.rng.bi();
            v.drift[i] += (v.driftT[i] - v.drift[i]) * std::min (1.0f, dt * 1.2f);
            const float sp = nv > 1 ? ((float) i / (float) (nv - 1)) * 2.0f - 1.0f : 0.0f;
            const float cents = sp * detCents + v.drift[i] * wander;
            v.sawInc[i] = std::min (0.45f, mtof (semi + cents * 0.01f) / fs);
            const float ang = (0.5f + 0.5f * sp * spread) * kPi * 0.5f;
            v.gL[i] = std::cos (ang); v.gR[i] = std::sin (ang);
        }
        const float d0 = v.drift[0] * wander * 0.005f;
        v.mInc   = std::min (0.45f, mtof (semi + d0) / fs);
        v.sInc[0] = std::min (0.45f, mtof (semi + S->stackA - d0) / fs);
        v.sInc[1] = std::min (0.45f, mtof (semi + S->stackB + d0) / fs);
        v.subInc = mtof (semi - 12.0f) / fs;
        v.shInc  = std::min (0.45f, mtof (semi + 12.07f) / fs);
        v.pwmPh  = wrap01 (v.pwmPh + 0.27f * dt);
        v.pw     = 0.5f + 0.42f * S->pwm * std::sin (kTwoPi * v.pwmPh);

        const float kt  = ((float) v.note - 60.0f) / 12.0f * 0.4f;
        const float env = S->envAmt * v.fenv.v;
        const float nyq = fs * 0.45f;
        const float cL = clampf (cutBase * std::exp2 (kt + env + lfoDepth * lfoL), 25.0f, std::min (18000.0f, nyq));
        const float cR = clampf (cutBase * std::exp2 (kt + env + lfoDepth * lfoR), 25.0f, std::min (18000.0f, nyq));
        v.gfL = std::tan (kPi * cL / fs);
        v.gfR = std::tan (kPi * cR / fs);
        v.k   = kRes;
    }

    inline void renderVoice (Voice& v, float& outL, float& outR)
    {
        const int nv = clampi (S->sawVoices, 1, kMaxSaws);
        float sl = 0, sr = 0;
        if (S->sawLevel > 0.0f)
        {
            for (int i = 0; i < nv; ++i)
            {
                float& ph = v.sawPh[i];
                ph += v.sawInc[i]; if (ph >= 1.0f) ph -= 1.0f;
                const float s = 2.0f * ph - 1.0f - polyBlep (ph, v.sawInc[i]);
                sl += s * v.gL[i]; sr += s * v.gR[i];
            }
            const float norm = S->sawLevel * 1.25f / std::sqrt ((float) nv);
            sl *= norm; sr *= norm;
        }

        float mono = 0;
        v.mPh = wrap01 (v.mPh + v.mInc);
        if (S->morphLevel > 0.0f) mono += morphOsc (v.mPh, v.mInc, S->morphShape, v.pw) * S->morphLevel;
        if (S->stackLevel > 0.0f)
        {
            v.sPh[0] = wrap01 (v.sPh[0] + v.sInc[0]); v.sPh[1] = wrap01 (v.sPh[1] + v.sInc[1]);
            if (std::fabs (S->stackA) > 0.01f) mono += morphOsc (v.sPh[0], v.sInc[0], S->morphShape, v.pw) * S->stackLevel;
            if (std::fabs (S->stackB) > 0.01f) mono += morphOsc (v.sPh[1], v.sInc[1], S->morphShape, v.pw) * S->stackLevel * 0.8f;
        }
        v.subPh = wrap01 (v.subPh + v.subInc);
        if (S->subLevel > 0.0f) mono += std::sin (kTwoPi * v.subPh) * S->subLevel;
        v.shPh = wrap01 (v.shPh + v.shInc);
        if (shimLayer > 0.001f) mono += (4.0f * std::fabs (v.shPh - 0.5f) - 1.0f) * shimLayer;
        if (noiseLvl > 0.001f)
        {
            const float w = v.rng.bi();
            v.pink = v.pink * 0.92f + w * 0.08f;
            mono += (v.pink * 2.2f + w * 0.25f) * noiseLvl;
        }

        float xl = fastTanh ((sl + mono) * 0.7f) * 1.3f;
        float xr = fastTanh ((sr + mono) * 0.7f) * 1.3f;
        float lpl, bpl, lpr, bpr, yl, yr;
        v.aL.process (xl, v.gfL, v.k, lpl, bpl);
        v.aR.process (xr, v.gfR, v.k, lpr, bpr);
        switch (S->filterMode)
        {
            case LP24:
            {
                float l2, b2, r2, c2;
                v.bL.process (lpl, v.gfL, 1.41f, l2, b2);
                v.bR.process (lpr, v.gfR, 1.41f, r2, c2);
                yl = l2; yr = r2; break;
            }
            case BP:
                yl = 0.3f * lpl + bpl * (0.45f + v.k * 0.6f);
                yr = 0.3f * lpr + bpr * (0.45f + v.k * 0.6f);
                break;
            default: yl = lpl; yr = lpr; break;
        }

        v.fenv.next();
        const float a = v.amp.next();
        const float gain = a * (0.55f + 0.45f * v.vel) * 0.2f;
        outL += yl * gain; outR += yr * gain;
        if (v.amp.st == Env::Idle) { v.active = false; v.gate = false; }
    }

    void startVoice (int note, float vel)
    {
        Voice* best = nullptr;
        for (auto& v : voices) if (! v.active) { best = &v; break; }
        if (best == nullptr)
        {
            uint32_t oldest = UINT32_MAX;
            for (auto& v : voices) if (! v.gate && v.age < oldest) { oldest = v.age; best = &v; }
        }
        if (best == nullptr)
        {
            uint32_t oldest = UINT32_MAX;
            for (auto& v : voices) if (v.age < oldest) { oldest = v.age; best = &v; }
        }
        Voice& v = *best;
        const bool fresh = ! v.active;
        if (fresh)
        {
            for (int i = 0; i < kMaxSaws; ++i) { v.sawPh[i] = v.rng.uni(); v.drift[i] = v.rng.bi() * 0.5f; v.driftT[i] = v.rng.bi(); }
            v.mPh = v.rng.uni(); v.sPh[0] = v.rng.uni(); v.sPh[1] = v.rng.uni(); v.subPh = 0; v.shPh = v.rng.uni();
            v.aL.reset(); v.bL.reset(); v.aR.reset(); v.bR.reset();
            v.amp.v = 0; v.fenv.v = 0;
        }
        v.note = note; v.vel = vel; v.target = (float) note;
        v.curNote = (P.glide > 0.001f && lastNote >= 0) ? lastNote : (float) note;
        if (! fresh && P.glide <= 0.001f) v.curNote = (float) note;
        lastNote = (float) note;
        v.active = true; v.gate = true; v.age = ++ageCounter;
        v.amp.gate (true); v.fenv.gate (true);
        voiceControl (v, kCtrl);
    }

    void releaseVoiceObj (Voice& v) { v.gate = false; v.amp.gate (false); v.fenv.gate (false); }
    void releaseNote (int note) { for (auto& v : voices) if (v.gate && v.note == note) releaseVoiceObj (v); }
    void releaseAll() { for (auto& v : voices) if (v.gate) releaseVoiceObj (v); arpVoiceNote = -1; }

    // ---- arpegiador
    void rebuildArp()
    {
        const bool wasEmpty = seq.empty();
        seq.clear();
        if (P.arpMode == ArpOff) return;
        std::vector<int> src = sources();
        if (src.empty()) { if (arpVoiceNote >= 0) releaseNote (arpVoiceNote); arpVoiceNote = -1; return; }
        std::sort (src.begin(), src.end());
        const int oct = clampi (P.arpOct, 1, 4);

        if (P.arpMode == ArpScaleRun)
        {
            const Scale& sc = kScales[clampi (P.scale, 0, kNumScales - 1)];
            const int root = src.front();
            std::vector<int> up;
            for (int o = 0; o < oct; ++o)
                for (int d = 0; d < sc.n; ++d) up.push_back (root + 12 * o + sc.deg[d]);
            up.push_back (root + 12 * oct);
            seq = up;
            for (int i = (int) up.size() - 2; i >= 1; --i) seq.push_back (up[(size_t) i]);
        }
        else
        {
            std::vector<int> up;
            for (int o = 0; o < oct; ++o) for (int n : src) up.push_back (n + 12 * o);
            switch (P.arpMode)
            {
                case ArpDown: seq.assign (up.rbegin(), up.rend()); break;
                case ArpUpDown:
                    seq = up;
                    for (int i = (int) up.size() - 2; i >= 1; --i) seq.push_back (up[(size_t) i]);
                    break;
                default: seq = up; break;
            }
        }
        if (wasEmpty) { arpIdx = 0; arpCount = 0; }
    }

    void arpTick()
    {
        if (gateCount > 0 && (gateCount -= 1.0) <= 0 && arpVoiceNote >= 0)
        {
            releaseNote (arpVoiceNote);
            arpVoiceNote = -1;
        }
        if (seq.empty()) return;
        arpCount -= 1.0;
        if (arpCount > 0) return;

        const double step = kArpRateBeats[clampi (P.arpRate, 0, kNumArpRates - 1)] * 60.0 / std::max (30.0, P.bpm) * fs;
        arpCount += step;
        if (arpCount < 1) arpCount = step;
        int note;
        if (P.arpMode == ArpRandom) note = seq[(size_t) (grng.u() % (uint32_t) seq.size())];
        else note = seq[(size_t) (arpIdx++ % (int) seq.size())];
        if (arpVoiceNote >= 0) releaseNote (arpVoiceNote);
        startVoice (std::min (127, note), lastVel);
        arpVoiceNote = note;
        gateCount = step * 0.8;
    }
};

} // namespace cymatics
