// Tests for the sound engine without JUCE: linking, the ending, repeatable chaos, hiss.
#include "Ending.h"
#include "Chaos.h"
#include "Cloud.h"
#include "Tape.h"
#include "Demon.h"
#include "Vocoder.h"
#include "Output.h"
#include <cstdio>
#include <cstring>

using namespace gz;
static const float SR = 48000.0f;
static int fails = 0;
static void check (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++fails; }

using Buf = std::vector<float>;
struct St { Buf l, r; };

// a small band: kick + bass, a held chord, a "voice"
static St song (int which, double seconds, double bpm)
{
    const int n = (int) (seconds * SR); St s; s.l.resize ((size_t) n); s.r.resize ((size_t) n);
    Rng rn (99u + (uint32_t) which);
    double ph = 0.0; float lp = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / (double) SR, beat = t * bpm / 60.0, b = beat - std::floor (beat);
        float x = 0.0f, y = 0.0f;
        if (which == 0) { ph += (45.0 + 110.0 * std::exp (-b * 22.0)) / SR; x = y = 0.75f * (float) (std::sin (6.2831853 * ph) * std::exp (-b * 5.0)) * (float) std::min (1.0, b * 300.0); }
        if (which == 1) { for (double f : { 220.0, 277.2, 329.6 }) { x += 0.12f * (float) std::sin (6.2831853 * f * t); y += 0.12f * (float) std::sin (6.2831853 * f * 1.002 * t); } }
        if (which == 2) { lp += 0.2f * (rn.bi() - lp); const float e = (float) (0.5 - 0.5 * std::cos (6.2831853 * beat * 2.0)); x = y = e * (0.25f * (float) std::sin (6.2831853 * 170.0 * t + 3.0 * std::sin (6.2831853 * 170.0 * t)) + 0.1f * lp); }
        s.l[(size_t) i] = x; s.r[(size_t) i] = y;
    }
    return s;
}

struct Track { EndingEngine eng; std::shared_ptr<TrackTape> tape = std::make_shared<TrackTape> (SR); EndingEngine::Params p; Track() { eng.prepare (SR, 512); } };

// plays all tracks together from a song position; returns each track's output
static std::vector<St> play (std::vector<St> in, std::vector<EndingEngine::Params> ps, double bpm, double fromSec, int block, int partnerOf0 = -1, bool reverseOrder = false)
{
    std::vector<std::unique_ptr<Track>> tr;
    for (auto& p : ps) { tr.push_back (std::make_unique<Track>()); tr.back()->p = p; }
    const int n = (int) in[0].l.size(), start = (int) (fromSec * SR);
    const double pps = bpm / 60.0 / SR;
    for (int pos = start; pos < n; pos += block)
        for (size_t kk = 0; kk < tr.size(); ++kk)
        {
            const size_t k = reverseOrder ? tr.size() - 1 - kk : kk;
            const int m = std::min (block, n - pos);
            EndingEngine::Clock c { true, pos * pps, pps, 4.0, pos };
            const TrackTape* other = k == 0 && partnerOf0 >= 0 ? tr[(size_t) partnerOf0]->tape.get() : nullptr;
            tr[k]->eng.process (in[k].l.data() + pos, in[k].r.data() + pos, m, tr[k]->p, c, *tr[k]->tape, other);
        }
    return in;
}

static float peakIn (const St& s, double a, double b)
{
    float p = 0.0f;
    for (int i = (int) (a * SR); i < std::min ((int) s.l.size(), (int) (b * SR)); ++i) p = std::max (p, std::max (std::abs (s.l[(size_t) i]), std::abs (s.r[(size_t) i])));
    return p;
}
static double rmsIn (const St& s, double a, double b)
{
    double e = 0.0; int c = 0;
    for (int i = (int) (a * SR); i < std::min ((int) s.l.size(), (int) (b * SR)); ++i) { e += 0.5 * (s.l[(size_t) i] * s.l[(size_t) i] + s.r[(size_t) i] * s.r[(size_t) i]); ++c; }
    return 10.0 * std::log10 (e / std::max (1, c) + 1e-20);
}
static float maxDiff (const St& x, const St& y, double a, double b)
{
    float d = 0.0f;
    for (int i = (int) (a * SR); i < std::min ((int) x.l.size(), (int) (b * SR)); ++i) d = std::max (d, std::max (std::abs (x.l[(size_t) i] - y.l[(size_t) i]), std::abs (x.r[(size_t) i] - y.r[(size_t) i])));
    return d;
}
static int clicks (const St& s, double from, double to)
{
    const int win = 240, n = (int) s.l.size(); Buf d ((size_t) n, 0.0f); std::vector<double> q ((size_t) n + 1, 0.0);
    for (int i = 2; i < n; ++i) d[(size_t) i] = s.l[(size_t) i] - 2 * s.l[(size_t) i - 1] + s.l[(size_t) i - 2];
    for (int i = 0; i < n; ++i) q[(size_t) i + 1] = q[(size_t) i] + (double) d[(size_t) i] * d[(size_t) i];
    int c = 0, last = -9999;
    for (int i = std::max (win + 2, (int) (from * SR)); i < std::min (n - win, (int) (to * SR)); ++i)
    {
        const double e = std::sqrt (std::max (0.0, q[(size_t) (i + win)] - q[(size_t) (i - win)] - (double) d[(size_t) i] * d[(size_t) i]) / (2.0 * win));
        if (std::abs (d[(size_t) i]) > 0.02 && std::abs (d[(size_t) i]) > 10.0 * e && i - last > 200) { ++c; last = i; std::printf ("      click at %.3f s  size %.4f\n", i / (double) SR, d[(size_t) i]); }
    }
    return c;
}
static void writeWav (const char* path, const St& s)
{
    FILE* f = std::fopen (path, "wb"); if (f == nullptr) return;
    const uint32_t n = (uint32_t) s.l.size(), bytes = n * 4, rate = (uint32_t) SR, br = rate * 4, riff = 36 + bytes, sixteen = 16; const uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
    std::fwrite ("RIFF", 1, 4, f); std::fwrite (&riff, 4, 1, f); std::fwrite ("WAVEfmt ", 1, 8, f); std::fwrite (&sixteen, 4, 1, f); std::fwrite (&pcm, 2, 1, f); std::fwrite (&ch, 2, 1, f);
    std::fwrite (&rate, 4, 1, f); std::fwrite (&br, 4, 1, f); std::fwrite (&al, 2, 1, f); std::fwrite (&bits, 2, 1, f); std::fwrite ("data", 1, 4, f); std::fwrite (&bytes, 4, 1, f);
    for (uint32_t i = 0; i < n; ++i) { int16_t v[2] = { (int16_t) (clampf (s.l[i], -1, 1) * 32767), (int16_t) (clampf (s.r[i], -1, 1) * 32767) }; std::fwrite (v, 2, 2, f); }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    const double bpm = 112.0, bar = 4 * 60.0 / bpm;
    EndingEngine::Params base; base.on = true; base.bar = 7; base.buildBars = 4; base.lengthBars = 8; base.variation = 3;
    const double E = 6 * bar, B0 = 2 * bar, X = 14 * bar, total = 18 * bar;
    const std::vector<St> in { song (0, total, bpm), song (1, total, bpm), song (2, total, bpm) };
    const int roles[3] = { EndingEngine::Scatter, EndingEngine::CloudMelt, EndingEngine::HoldOut };
    std::vector<EndingEngine::Params> ps;
    for (int k = 0; k < 3; ++k) { auto p = base; p.role = roles[k]; p.uid = 100u + (uint32_t) k; ps.push_back (p); }
    ps[0].fuse = 0.5f;

    std::printf ("--- ending\n");
    const auto A = play (in, ps, bpm, 0.0, 256, 2);
    for (int k = 0; k < 3; ++k) check (maxDiff (A[(size_t) k], in[(size_t) k], 0.0, B0 - 0.001) == 0.0f, "untouched before the build");
    check (maxDiff (A[0], in[0], B0, E) > 0.1f, "build changes the sound");
    check (peakIn (A[0], E - 0.05, E - 0.005) < 1e-4f && peakIn (A[1], E - 0.05, E - 0.005) < 1e-4f, "tiny silence before the 1");
    check (peakIn (A[0], E, E + 0.2) > 0.1f, "explosion lands on the 1");
    for (int k = 0; k < 3; ++k) check (peakIn (A[(size_t) k], X + 0.001, total) == 0.0f, "silence after the end");

    std::printf ("--- same every time\n");
    const auto A2 = play (in, ps, bpm, 0.0, 256, 2);
    const auto A3 = play (in, ps, bpm, 0.0, 512, 2, true);
    const auto A4 = play (in, ps, bpm, B0 - 1.3, 256, 2);
    for (int k = 0; k < 3; ++k) check (maxDiff (A[(size_t) k], A2[(size_t) k], 0, total) == 0.0f, "second playback identical");
    for (int k = 0; k < 3; ++k) { const float d = maxDiff (A[(size_t) k], A3[(size_t) k], 0, total); std::printf ("      difference %.5f\n", d); check (d < 0.06f, "other block size and track order: the same pieces"); }
    for (int k = 0; k < 3; ++k) { const float d = maxDiff (A[(size_t) k], A4[(size_t) k], B0, total); std::printf ("      difference %.5f\n", d); check (d < 0.06f, "started later: the same pieces"); }
    auto pv = ps; for (auto& p : pv) p.variation = 4;
    check (maxDiff (A[0], play (in, pv, bpm, 0.0, 256, 2)[0], E, X) > 0.05f, "Variation gives a different explosion");
    auto pf = ps; pf[0].fuse = 0.0f;
    check (maxDiff (A[0], play (in, pf, bpm, 0.0, 256, 2)[0], E, X) > 0.05f, "Fuse really brings in the other track");

    std::printf ("--- every role x every finish\n");
    static const char* rn[] = { "Scatter", "Blast", "HoldOut", "Cloud", "Chopper", "FinalStop", "SitOut" };
    for (int role = 0; role < EndingEngine::NumRoles; ++role)
        for (int fin = 0; fin < 4; ++fin)
            for (int src = 0; src < 3; ++src)
            {
                auto p = base; p.role = role; p.finish = fin; p.uid = 7u + (uint32_t) (role * 10 + fin); p.density = fin * 0.33f; p.twist = 1.0f; p.echo = 0.8f; p.space = 0.9f;
                const auto o = play ({ in[(size_t) src] }, { p }, bpm, 0.0, 256)[0];
                const float pk = peakIn (o, 0, total); bool nan = false; for (float v : o.l) if (! std::isfinite (v)) nan = true;
                const int c = src == 1 ? clicks (o, B0, total) : 0;       // the sine chord is the hardest case for clicks
                const double quiet = rmsIn (o, E, E + 2 * bar) - rmsIn (in[(size_t) src], 0, B0);
                const bool bad = nan || pk > 1.0f || c > 0 || std::abs (quiet) > 9.0;
                if (bad || fin == 0) std::printf ("%s %-10s finish %d source %d  peak %.2f  explosion vs song %+.1f dB  clicks %d%s\n", bad ? "FAIL" : "ok  ", rn[role], fin, src, pk, quiet, c, nan ? " NaN" : "");
                if (bad) ++fails;
            }
    { auto p = base; p.comeBack = true; const auto o = play ({ in[1] }, { p }, bpm, 0, 256)[0]; check (maxDiff (o, in[1], X + 0.02, total) < 1e-5f, "come back to the song"); }
    { auto p = base; p.on = false; const auto o = play ({ in[1] }, { p }, bpm, 0, 256)[0]; check (maxDiff (o, in[1], 0, total) == 0.0f, "switched off: untouched"); }

    std::printf ("--- linking\n");
    {
        auto a = std::make_shared<LinkMember>(), b = std::make_shared<LinkMember>(), c = std::make_shared<LinkMember>();
        auto g1 = LinkHub::get().join (0, a, 11), g2 = LinkHub::get().join (0, b, 12), g3 = LinkHub::get().join (77, c, 13);
        check (g1 == g2 && g1->members().size() == 2, "two fresh copies find each other");
        check (g3 != g1, "another song stays separate");
        check (a->uid.load() != b->uid.load() && a->uid.load() != 0, "each has its own number");
        auto d = std::make_shared<LinkMember>(); d->uid = a->uid.load(); LinkHub::get().join (g1->id, d, 14);
        check (d->uid.load() != a->uid.load(), "a copied plugin gets a new number");
        g1->remove (b); check (g1->members().size() == 2, "signing out");
    }

    std::printf ("--- chaos is repeatable\n");
    {
        auto run = [&] (double from, int block, uint32_t seed)
        {
            ChaosEngine e; e.prepare (SR); St s = in[2]; ChaosEngine::Params p; p.amount = 0.8f; p.seed = seed; const double pps = bpm / 60.0 / SR;
            for (int pos = (int) (from * SR); pos < (int) s.l.size(); pos += block)
            { ChaosEngine::Clock c; c.synced = true; c.ppq = pos * pps; c.ppqPerSample = pps; c.beatSamples = 1.0 / pps; c.stepSamples = 0.25 / pps; e.process (s.l.data() + pos, s.r.data() + pos, std::min (block, (int) s.l.size() - pos), p, c); }
            return s;
        };
        const auto a = run (0, 256, 1), b = run (0, 256, 1), late = run (3 * bar - 0.4, 256, 1), other = run (0, 256, 2);
        check (maxDiff (a, b, 0, total) == 0.0f, "second playback identical");
        check (maxDiff (a, late, 4 * bar, total) < 1e-4f, "started later: the same chops");
        check (maxDiff (a, other, 4 * bar, total) > 0.05f, "Variation gives different chops");
    }
    {
        auto run = [&] (int from) { GrainCloud g; g.prepare (SR); St s = in[1]; GrainCloud::Params p; p.mix = 0.6f; p.locked = true;
            for (int pos = from; pos < (int) s.l.size(); pos += 256) { p.songSample = pos; g.process (s.l.data() + pos, s.r.data() + pos, std::min (256, (int) s.l.size() - pos), p); } return s; };
        check (maxDiff (run (0), run (48000), 4.0, total) < 1e-3f, "cloud: started later, the same grains");
    }
    std::printf ("--- hiss\n");
    {
        TapeAge t; t.prepare (SR); TapeAge::Params p; p.hiss = 1.0f; p.crush = 0.8f; St s; s.l.assign ((size_t) SR * 4, 0.0f); s.r = s.l;
        for (int i = 0; i < (int) SR; ++i) s.l[(size_t) i] = s.r[(size_t) i] = 0.3f * std::sin (0.05f * (float) i);
        for (int pos = 0; pos < (int) s.l.size(); pos += 256) t.process (s.l.data() + pos, s.r.data() + pos, std::min (256, (int) s.l.size() - pos), p);
        check (peakIn (s, 3.0, 4.0) < 1e-5f, "full hiss + bit crush: silent once the sound stops");
    }
    if (argc > 1)
    {
        St mix; mix.l.assign (in[0].l.size(), 0.0f); mix.r = mix.l;
        for (auto& t : A) for (size_t i = 0; i < mix.l.size(); ++i) { mix.l[i] += 0.7f * t.l[i]; mix.r[i] += 0.7f * t.r[i]; }
        writeWav (argv[1], mix);
    }
    std::printf ("\n%s (%d)\n", fails == 0 ? "ALL PASSED" : "FAILED", fails);
    return fails == 0 ? 0 : 1;
}
