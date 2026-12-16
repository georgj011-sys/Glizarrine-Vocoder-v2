#pragma once
// ENDING: one explosion shared by all tracks.
//   before the build      the sound passes untouched (bit for bit)
//   build  -> bar         the track starts to stutter, faster and faster, then a tiny silence
//   bar    -> end         the track flies apart into pieces of what it just played, through echoes and a hall
//   finish                tape stop / dead stop / echoes fade / reverse out
//   after                 silence, or back to the song
// Everything is calculated from the song position and the Variation number. That is why it is identical on every
// playback and why it also works when you press play in the middle of it.
#include "Dsp.h"
#include "Space.h"
#include "Link.h"

namespace gz
{

class EndingEngine
{
public:
    enum Role { Scatter = 0, Blast, HoldOut, CloudMelt, Chopper, FinalStop, SitOut, NumRoles };
    enum Finish { TapeStop = 0, DeadStop, EchoesFade, ReverseOut };

    struct Params
    {
        bool on = false, comeBack = false;
        int bar = 97, buildBars = 4, lengthBars = 8, finish = TapeStop, variation = 1;
        float density = 0.5f, twist = 0.5f, space = 0.6f, echo = 0.5f;   // shared
        int role = Scatter;                                              // this track
        float amount = 1.0f, fuse = 0.0f;
        uint32_t uid = 1;
    };
    struct Clock { bool playing = false; double ppq = 0.0, ppqPerSample = 0.0, barPpq = 4.0; int64_t songSample = 0; };

    void prepare (float sampleRate, int maxBlock)
    {
        sr = sampleRate;
        echo.prepare (sr); hall.prepare (sr, maxBlock);
        postL.prepare ((int) (sr * 5.4f)); postR.prepare ((int) (sr * 5.4f));
        wetL.assign ((size_t) maxBlock, 0.0f); wetR = liveG = wetL;
        a = 0.0f; ac = onePoleCoef (0.004f, sr);
        wasInside = false; w = 0; planKey = 0; lastSample = -1; numFrags = 0;
    }

    // 0 = waiting, 1 = build, 2 = explosion, 3 = over. progress is 0..1 inside the phase
    int phase() const { return uiPhase.load(); }
    float progress() const { return uiProgress.load(); }

    void process (float* L, float* R, int n, const Params& p, const Clock& c, TrackTape& tape, const TrackTape* partner)
    {
        const double B = c.barPpq, E = (double) (std::max (1, p.bar) - 1) * B;       // the explosion
        const double B0 = E - std::max (1, p.buildBars) * B;                        // the build starts
        const double len = std::max (1, p.lengthBars) * B, X = E + len;             // the end
        const double finSec = (p.finish == ReverseOut ? 2.4 : 5.0) * sr * c.ppqPerSample;
        const double finLen = std::min (finSec, std::min (B, len * 0.5)), tail = p.finish == EchoesFade ? 2.0 * B : 0.0;
        const double p0 = c.ppq, p1 = c.ppq + n * c.ppqPerSample;
        const bool usable = c.playing && p.on && p.role != SitOut && c.ppqPerSample > 0.0;
        const bool inside = usable && p1 > B0 && ! (p.comeBack && p0 > X + tail + B);

        if (c.playing)
        {
            // the tape stops exactly where the explosion starts, so every track reads finished recordings
            int rec = n;
            if (inside && p1 > E && p0 < X) rec = p0 >= E ? 0 : std::min (n, (int) std::ceil ((E - p0) / c.ppqPerSample));
            if (rec > 0) tape.write (c.songSample, L, R, rec);
        }
        uiPhase.store (! usable || p0 < B0 ? 0 : (p0 < E ? 1 : (p0 < X ? 2 : 3)));
        uiProgress.store (! usable ? 0.0f : (p0 < E ? clampf ((float) ((p0 - B0) / (E - B0)), 0.0f, 1.0f) : clampf ((float) ((p0 - E) / len), 0.0f, 1.0f)));

        if (! inside && a < 1.0e-4f) { a = 0.0f; wasInside = false; return; }

        const double spb = 1.0 / std::max (1.0e-12, c.ppqPerSample);                // samples per beat
        const uint32_t seed = hash2 ((uint32_t) p.variation, p.uid);
        const bool jumped = std::abs (c.songSample - lastSample) > 2;
        lastSample = c.songSample + n;
        const float echoTime = (float) std::min (sr * 4.0, 0.75 * spb);
        if (inside && (! wasInside || jumped)) { echo.restart (echoTime, seed); hall.restart(); hp[0].reset(); hp[1].reset(); postL.clear(); postR.clear(); }
        wasInside = inside;
        // switched off or stopped in the middle: keep calculating for the few milliseconds of the fade back to the track

        // the song sample on which the explosion lands (the same number on every track)
        const double Es = (double) c.songSample + (E - c.ppq) * spb;
        planE = Es;
        if (p1 > E) makePlan (p, seed, B, len, finLen, spb, tape, partner);

        const bool stopOnly = p.role == FinalStop;
        const bool asleep = p0 > X + tail + 1.0e-9;                                  // nothing sounds any more

        // ---- pieces that sound in this block
        int active[maxActive], na = 0;
        const double t0 = p0 - E, t1 = p1 - E;
        if (! stopOnly && t1 > 0.0 && t0 < len)
            for (int k = 0; k < numFrags && na < maxActive; ++k)
                if (frags[k].t < t1 && frags[k].t + frags[k].len > t0) active[na++] = k;

        for (int i = 0; i < n; ++i)
        {
            const double q = p0 + i * c.ppqPerSample;
            float l = 0.0f, r = 0.0f, live = 0.0f;
            if (q < B0) live = 1.0f;
            else if (q < E)
            {
                if (stopOnly) live = 1.0f;
                else
                {
                    buildSample (q, B0, E, spb, c.songSample + i, p, seed, tape, L[i], R[i], l, r);
                    if ((i & 31) == 0)
                    {
                        const float t = (float) ((q - B0) / (E - B0));
                        hp[0].highPass (20.0f + 380.0f * t * t * p.amount, 0.7f, sr); hp[1].copyCoefs (hp[0]);
                    }
                    const float t = (float) ((q - B0) / (E - B0)), hm = std::min (1.0f, t * 8.0f);
                    const float fl = hp[0].process (l), fr = hp[1].process (r);
                    l += hm * (fl - l); r += hm * (fr - r);
                }
            }
            else if (q < X)
            {
                if (stopOnly) live = 1.0f;
                else
                {
                    const double ts = (q - E) * spb;
                    for (int k = 0; k < na; ++k) addPiece (frags[active[k]], ts, spb, Es, tape, partner, l, r);
                }
            }
            liveG[(size_t) i] = live;
            wetL[(size_t) i] = sanitize (l); wetR[(size_t) i] = sanitize (r);
        }

        // ---- echoes and hall. During the build they only open up slowly.
        if (! stopOnly && ! asleep)
        {
            const float tb = clampf ((float) ((p0 - B0) / (E - B0)), 0.0f, 1.0f);
            const float open = p0 < E ? 0.5f * tb * tb : 1.0f;
            EchoDelay::Params ep; ep.mix = 0.75f * p.echo * open * p.amount; ep.timeSamples = echoTime; ep.feedback = 0.35f + 0.45f * p.echo;
            ep.tone = 0.45f; ep.wobble = 0.25f; ep.pitch = 0;
            echo.process (wetL.data(), wetR.data(), n, ep);
            Reverb::Params rp; rp.mix = 0.8f * p.space * open * p.amount; rp.size = 0.6f + 0.4f * p.space; rp.damp = 0.45f; rp.decay = 1.2f; rp.predelayMs = 12.0f;
            hall.process (wetL.data(), wetR.data(), n, rp);
        }

        const double gap = std::min (0.25, 0.1 * (E - B0));                          // the tiny silence before the 1
        const double F = X - finLen, K = finLen * spb;
        const float aTarget = inside ? 1.0f : 0.0f;
        const double ms3 = 0.003 * sr * c.ppqPerSample;

        for (int i = 0; i < n; ++i)
        {
            const double q = p0 + i * c.ppqPerSample;
            const size_t s = (size_t) i;
            // everything that belongs to the ending, before the finish
            float l = L[i] * liveG[s] + wetL[s], r = R[i] * liveG[s] + wetR[s];
            if (q < E && ! stopOnly) { const float g = clampf ((float) ((E - gap - q) / ms3), 0.0f, 1.0f); l *= g; r *= g; }
            if (q >= E && ! stopOnly) { const float g = clampf ((float) ((q - E) / (0.5 * ms3)), 0.0f, 1.0f); l *= g; r *= g; }
            postL.write (w, l); postR.write (w, r);

            if (q >= F && q < X + tail)
            {
                const double k = (q - F) * spb, u = std::min (1.0, k / K);
                if (p.finish == TapeStop)
                {
                    const double pos = (double) w - 4.0 - k + (std::min (k, K) - 0.5 * K * u * u);
                    const float g = clampf ((float) (1.0 - u) * 4.0f, 0.0f, 1.0f);
                    const float in = clampf ((float) (k / (0.004 * sr)), 0.0f, 1.0f);
                    l += in * (postL.read (pos) * g - l); r += in * (postR.read (pos) * g - r);
                }
                else if (p.finish == ReverseOut)
                {
                    const double pos = (double) w - 4.0 - 2.0 * k;                  // the last bar runs backwards and swells into the cut
                    const bool ok = 2.0 * k < postL.size() - 16;
                    const float in = clampf ((float) (k / (0.004 * sr)), 0.0f, 1.0f), g = 0.45f + 0.55f * (float) u;
                    const float bl = ok ? postL.read (pos) * g : 0.0f, br = ok ? postR.read (pos) * g : 0.0f;
                    l += in * (bl - l); r += in * (br - r);
                }
                else if (p.finish == EchoesFade)
                {
                    const float g = clampf ((float) ((X + tail - q) / (finLen + tail)), 0.0f, 1.0f);
                    l *= g * g; r *= g * g;
                }
                const double cut = p.finish == EchoesFade ? X + tail : X;
                const float g = clampf ((float) ((cut - q) / ms3), 0.0f, 1.0f);
                l *= g; r *= g;
            }
            if (q >= X + tail) l = r = 0.0f;
            if (p.comeBack && q >= X) { const float g = clampf ((float) ((q - X) / ms3), 0.0f, 1.0f); l += L[i] * g; r += R[i] * g; }
            ++w;

            l = safe (l); r = safe (r);
            a += ac * (aTarget - a);
            if (aTarget > 0.5f && a > 0.9995f) a = 1.0f;
            L[i] += a * (l - L[i]); R[i] += a * (r - R[i]);
        }
    }

private:
    struct Frag
    {
        double t = 0.0, len = 0.0;              // when and how long, in beats after the explosion
        double src = 0.0;                       // where the piece starts, in beats before the explosion
        double rate = 1.0, rateEnd = 1.0;
        float gain = 0.0f, panA = 0.0f, panB = 0.0f;
        bool soft = false, fused = false, ok = false;
    };
    static constexpr int maxFrags = 400, maxActive = 48;

    // transparent up to -2 dBFS, then bends smoothly and never passes 0 dBFS
    static float safe (float x)
    {
        const float m = std::abs (x);
        if (m < 0.8f) return x;
        return (x > 0.0f ? 1.0f : -1.0f) * (0.8f + 0.2f * std::tanh ((m - 0.8f) * 5.0f));
    }

    static float stutterLength (float t) { return t < 0.45f ? 0.5f : (t < 0.7f ? 0.25f : (t < 0.875f ? 0.125f : 0.0625f)); }

    // is this beat of the build chopped? More and more often, and always near the end.
    static bool beatStutters (double beatPpq, double B0, double E, const Params& p, uint32_t seed)
    {
        const float t = (float) ((beatPpq - B0) / (E - B0));
        if (t < 0.0f) return false;
        Rng r (hash2 (seed + 501u, (uint32_t) (int64_t) std::llround (beatPpq)));
        r.nextU();
        static const float eager[NumRoles] = { 1.0f, 1.2f, 0.5f, 0.45f, 1.3f, 0.0f, 0.0f };
        const float prob = t > 0.8f ? 1.0f : (0.1f + 0.9f * t * t * 1.4f) * eager[std::min ((int) NumRoles - 1, std::max (0, p.role))];
        return r.uni() < prob * p.amount;
    }

    void buildSample (double q, double B0, double E, double spb, int64_t song, const Params& p, uint32_t seed, const TrackTape& tape,
                      float inL, float inR, float& l, float& r) const
    {
        const double beat = std::floor (q + 1.0e-7);
        const double into = std::max (0.0, q - beat);
        const double fade = 0.002 * sr;
        if (beatStutters (beat, B0, E, p, seed))
        {
            const double seg = stutterLength ((float) ((beat - B0) / (E - B0)));
            const double part = std::floor (into / seg + 1.0e-7), inSeg = (into - part * seg) * spb;
            const double src = (double) song - part * seg * spb;
            const double segLen = seg * spb;
            float g = clampf ((float) ((segLen - inSeg) / fade), 0.0f, 1.0f);
            if (part > 0.0) g *= clampf ((float) (inSeg / fade), 0.0f, 1.0f);
            else if (beatStutters (beat - 1.0, B0, E, p, seed)) g *= clampf ((float) (inSeg / fade), 0.0f, 1.0f);
            if (part < 1.0) { l = inL * g; r = inR * g; return; }
            if (! tape.holds (src - 2.0, src + 4.0)) return;
            l = tape.l.read (src) * g; r = tape.r.read (src) * g;
            return;
        }
        float g = 1.0f;
        if (beatStutters (beat - 1.0, B0, E, p, seed)) g = clampf ((float) (into * spb / fade), 0.0f, 1.0f);
        l = inL * g; r = inR * g;
    }

    void addPiece (const Frag& f, double ts, double spb, double Es, const TrackTape& own, const TrackTape* other, float& l, float& r) const
    {
        const double s = ts - f.t * spb, L = f.len * spb;
        if (! f.ok || s < 0.0 || s >= L) return;
        const TrackTape& tp = f.fused && other != nullptr ? *other : own;
        const double pos = Es - f.src * spb + f.rate * s + (f.rateEnd - f.rate) * s * s / (2.0 * L);
        const float u = (float) (s / L);
        float g = f.gain;
        if (f.soft) g *= hann (u);
        else
        {
            const double in = 0.002 * sr, out = std::max (0.006 * sr, 0.12 * L);
            g *= clampf ((float) (s / in), 0.0f, 1.0f);
            const float o = clampf ((float) ((L - s) / out), 0.0f, 1.0f);
            g *= o * o * (3.0f - 2.0f * o);
        }
        const float pan = f.panA + u * (f.panB - f.panA);
        l += tp.l.read (pos) * g * std::sqrt (1.0f - pan);
        r += tp.r.read (pos) * g * std::sqrt (1.0f + pan);
    }

    // writes the whole explosion once. It only depends on the settings, never on when you pressed play.
    void makePlan (const Params& p, uint32_t seed, double B, double len, double finLen, double spb, const TrackTape& own, const TrackTape* other)
    {
        auto mix = [] (uint32_t h, float x) { return hash2 (h, (uint32_t) (int) std::lround (x * 1000.0f)); };
        uint32_t key = hash2 (seed, (uint32_t) (p.bar * 64 + p.role * 8 + p.finish));
        for (float x : { p.density, p.twist, p.fuse, (float) len, (float) B, (float) p.buildBars, (float) spb, other != nullptr ? 1.0f : 0.0f }) key = mix (key, x);
        key = hash2 (key, (uint32_t) (own.from.load() & 0x7fffffff));
        if (other != nullptr) key = hash2 (key, (uint32_t) (other->from.load() & 0x7fffffff));
        if (key == planKey) return;
        planKey = key;

        Rng r (hash2 (seed, 9001u));
        r.nextU();
        numFrags = 0;
        // what can be used: the build, as far as the tape reaches. The last moment is left out, other tracks may still be writing it.
        const double margin = std::max (0.5, 0.4 * sr / spb);
        const double reach = std::max (margin + 1.0, std::min ((double) std::max (1, p.buildBars) * B, (double) own.capacity() / spb - 0.5));
        const double stop = p.finish == EchoesFade ? len - finLen : len;
        const double base = 1.0 - 0.75 * p.density;                                   // beats between two pieces at the start
        auto pick = [&r] (std::initializer_list<double> v) { return v.begin()[r.range ((int) v.size())]; };

        double t = 0.0;
        while (t < stop - 0.05 && numFrags < maxFrags)
        {
            const double u = t / len;
            Frag f;
            double step = base * (1.0 + 5.0 * u * u);
            double size = pick ({ 0.25, 0.5, 0.5, 0.75, 1.0 }) * (1.0 + 1.5 * u);
            double rate = 1.0, rateEnd = 1.0;
            float gain = (float) std::pow (1.0 - u, 0.6), wide = 0.35f + 0.6f * (float) u;
            bool sound = true;
            if (r.uni() < p.twist * (0.5f + 0.5f * (float) u)) rate = rateEnd = pick ({ 0.5, 2.0, 0.7491535, 1.4983071, -1.0, -0.5, -1.0 });

            switch (p.role)
            {
                case Blast:      // everything at once, gone before the middle
                    step = 0.5 * base * (1.0 + 10.0 * u); size *= 0.8;
                    gain = (float) std::max (0.0, 1.0 - u / 0.45); wide = 0.9f; sound = gain > 0.02f;
                    break;
                case HoldOut:    // keeps its loop longest, then slows down and breaks
                    step = u < 0.5 ? 0.5 : 1.0; size = step * (u < 0.5 ? 0.95 : 1.4);
                    rate = u < 0.4 ? 1.0 : 1.0 - 0.6 * (u - 0.4) / 0.6; rateEnd = u < 0.6 ? rate : rate * 0.6;
                    gain = u < 0.6 ? 0.9f : 0.9f * (float) (1.0 - 0.6 * (u - 0.6) / 0.4); wide = 0.15f + 0.4f * (float) u;
                    break;
                case CloudMelt:  // long, soft, floating
                    step = 0.5 * base + 0.25; size = pick ({ 2.0, 3.0, 4.0 }); rate = rateEnd = pick ({ 1.0, 0.5, 0.5, 2.0, 0.25, -0.5 });
                    f.soft = true; gain = 0.9f * (float) std::pow (1.0 - u, 0.4); wide = 0.9f;
                    break;
                case Chopper:    // stays on the grid, but more and more steps are missing
                    step = 0.5; size = pick ({ 0.2, 0.25, 0.45 });
                    sound = r.uni() < 1.0 - 0.8 * u; wide = 0.75f;
                    break;
                default: break;
            }
            // pieces start on the grid and drift off it as the song falls apart
            const double drift = p.role == Chopper ? 0.0 : 0.35 * u * u * (double) r.bi() * step;
            f.t = std::max (0.0, t + drift);
            f.len = std::min (size, stop - f.t);
            f.rate = rate; f.rateEnd = rateEnd;
            if (u > 0.5 && rate > 0.0 && r.uni() < 0.35f * p.twist) f.rateEnd = rate * 0.45;      // falls in pitch while it plays

            // cut on half beats, so most pieces begin with a hit
            const double travel = 0.5 * (std::abs (f.rate) + std::abs (f.rateEnd)) * f.len;
            if (travel > reach - margin - 0.1) { const double k = std::max (0.05, (reach - margin - 0.1) / travel); f.len *= k; }
            const double trav = 0.5 * (std::abs (f.rate) + std::abs (f.rateEnd)) * f.len;
            const double lo = margin + (f.rate > 0.0 ? trav : 0.0), hi = reach - (f.rate > 0.0 ? 0.0 : trav) - 0.05;
            double src = p.role == HoldOut ? std::min (hi, std::max (lo, std::floor (hi) - std::fmod (t, 2.0)))
                                           : lo + (hi - lo) * (double) r.uni();
            const double snapped = std::floor (src * 2.0) * 0.5;
            if (snapped >= lo && snapped <= hi) src = snapped;
            if (numFrags == 0 && p.role != CloudMelt) { src = std::min (hi, std::max (lo, std::floor (hi))); gain = 1.0f; sound = true; }  // the hit on the 1
            f.src = src; f.gain = gain;
            const float side = r.bi() * wide;
            f.panA = clampf (side * 0.4f, -0.95f, 0.95f); f.panB = clampf (side, -0.95f, 0.95f);
            if (p.role == Chopper) f.panA = f.panB = (numFrags & 1) ? wide * 0.8f : -wide * 0.8f;
            f.fused = r.uni() < p.fuse && other != nullptr;

            // only use what has really been recorded (pressing play in the middle of the build leaves holes)
            const double first = -f.src * spb, last = first + (f.rate > 0.0 ? 1.0 : -1.0) * trav * spb;
            const double e = planE;
            auto has = [&] (const TrackTape& tp) { return tp.holds (e + std::min (first, last) - 4.0, e + std::max (first, last) + 4.0); };
            if (f.fused && ! has (*other)) f.fused = false;
            f.ok = has (f.fused ? *other : own);
            if (sound && f.len > 0.02) frags[numFrags++] = f;
            t += std::max (0.06, step);
        }
        // many pieces at once must not get louder than the song was
        double energy = 0.0;
        const double window = std::max (1.0, 0.25 * len);
        for (int k = 0; k < numFrags; ++k) if (frags[k].t < window) energy += frags[k].gain * frags[k].gain * frags[k].len * (frags[k].soft ? 0.375 : 0.9);
        const float norm = (p.role == Blast ? 1.5f : 1.0f) * (float) std::min (1.0, 1.0 / std::sqrt (std::max (0.1, energy / window)));
        for (int k = 0; k < numFrags; ++k) frags[k].gain *= norm;
    }

    float sr = 48000.0f, a = 0.0f, ac = 0.01f;
    EchoDelay echo;
    Reverb hall;
    Biquad hp[2];
    History postL, postR;
    std::vector<float> wetL, wetR, liveG;
    Frag frags[maxFrags];
    int numFrags = 0;
    uint32_t planKey = 0;
    double planE = 0.0;
    int64_t w = 0, lastSample = -1;
    bool wasInside = false;
    std::atomic<int> uiPhase { 0 };
    std::atomic<float> uiProgress { 0.0f };
};

} // namespace gz
