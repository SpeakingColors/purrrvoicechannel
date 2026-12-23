// Timing test: 1) the real delay of the engine against the latency it reports, 2) how long after a knob moves the sound
// starts to change and when it has made 90 % of the way, 3) CPU load. Build: g++ -O3 -std=c++17 -Iinclude tests/timing.cpp -o timing
#include "purrvc/VoiceDsp.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <vector>
using namespace purrvc;
int main() {
    int bad = 0; const int B = 64;
    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        // 1) delay: band-limited pulse through the neutral setting, position by cross-correlation
        VoiceDsp d(sr); d.T.tcol = 0; d.T.tvoice = 0; d.T.gpos = 0; d.T.ratio = 1;
        const int N = 64 * 400; std::vector<float> x(N), l(N), r(N); uint32_t z = 1; float lp = 0;
        for (auto& v : x) { z = z * 1664525u + 1013904223u; lp += 0.3f * ((float)((double)z / 2147483648.0 - 1) * 0.1f - lp); v = lp; }
        for (int s = 0; s < N; s += B) d.process(&x[s], &x[s], &l[s], &r[s], B);
        double best = -1; int bi = 0; for (int k = 0; k < 400; ++k) { double c = 0; for (int i = N / 2; i < N - 1; ++i) c += (double)l[i] * x[i - k]; if (c > best) { best = c; bi = k; } }
        printf("%.0f Hz: reported latency %d samples (%.2f ms), measured %d\n", sr, d.latencyNow(), 1000.0 * d.latencyNow() / sr, bi); if (std::abs(bi - d.latencyNow()) > 1) ++bad;
        // 2) knob to sound: two engines, same input, one gets the change; first sample where they differ and 90 % of the final difference
        struct K { const char* n; std::function<void(Params&)> f; };
        const K ks[] = { { "Gain", [](Params& T) { T.gpos = 40; } }, { "Colour", [](Params& T) { T.tcol = 100; } }, { "Voicing", [](Params& T) { T.tvoice = 300; } }, { "Mid-2 EQ", [](Params& T) { T.m2g = 12; } },
                         { "High pass", [](Params& T) { T.hpon = true; T.hpf = 500; } }, { "Output", [](Params& T) { T.out = -12; } }, { "Threshold", [](Params& T) { T.ratio = 8; T.thr = -40; } }, { "Lift", [](Params& T) { T.lift = 100; } }, { "Tube", [](Params& T) { T.tube = 0; } } };
        for (auto& k : ks) {
            VoiceDsp a(sr), b(sr); a.T.mono = b.T.mono = true; a.T.tcol = b.T.tcol = 50; a.T.lmt = b.T.lmt = false; const int M = (int)(sr * 1.2) / B * B, at = (int)(sr * 0.5) / B * B; std::vector<float> in(M), oa(M), ob(M), t(M);
            for (int i = 0; i < M; ++i) in[i] = 0.1f * (float)(std::sin(2 * 3.14159265 * 220 * i / sr) + 0.5 * std::sin(2 * 3.14159265 * 3300 * i / sr));
            for (int s = 0; s < M; s += B) { if (s == at) k.f(b.T); a.process(&in[s], &in[s], &oa[s], &t[s], B); b.process(&in[s], &in[s], &ob[s], &t[s], B); }
            int first = -1; for (int i = at; i < M; ++i) if (std::fabs(oa[i] - ob[i]) > 1e-4) { first = i - at; break; }
            const int w = (int)(sr / 110); auto e = [&](int s) { double q = 0; for (int i = s; i < s + w; ++i) q += std::pow((double)oa[i] - ob[i], 2); return std::sqrt(q / w); };
            const double fin = e(M - w - 1); int full = -1; for (int s = at; s + w < M; s += 16) if (e(s) > 0.9 * fin) { full = s - at; break; }
            const int own = first - a.latencyNow(); printf("  %-10s first change %5.2f ms after the knob (%.2f ms of it is the reported latency), 90 %% after %5.1f ms\n", k.n, 1000.0 * first / sr, 1000.0 * a.latencyNow() / sr, 1000.0 * full / sr);
            if (first < 0 || 1000.0 * own / sr > 6) ++bad;
        }
        // 3) CPU: stereo, everything on
        VoiceDsp c(sr); c.T.tcol = 100; c.T.tvoice = 300; c.T.ratio = 4; c.T.ds = 50; c.T.eon = true; c.T.hpon = c.T.lpon = true; c.T.hps = c.T.lps = 4; c.T.lift = 60; const int S = (int)(sr * 6) / B * B; std::vector<float> q(B), ql(B), qr(B); for (int i = 0; i < B; ++i) q[i] = 0.2f * (float)std::sin(i * 0.3);
        const auto t0 = std::chrono::steady_clock::now(); for (int s = 0; s < S; s += B) c.process(q.data(), q.data(), ql.data(), qr.data(), B);
        const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); printf("  CPU with everything on: %.1f %% of one core here\n", 100 * el / 6);
    }
    // 4) the sound must not depend on the DAW's buffer size
    { const int N = 48000; std::vector<float> x(N), ref, r(N); for (int i = 0; i < N; ++i) x[i] = 0.2f * (float)std::sin(i * 0.03) * (i % 24000 < 9000 ? 1.0f : 0.05f);
      for (int bs : { 128, 1, 7, 100, 441, 513 }) { VoiceDsp d(48000); d.T.tcol = 80; d.T.tvoice = 250; d.T.ratio = 4; d.T.lift = 100; std::vector<float> l(N); for (int s = 0; s < N; s += bs) d.process(&x[s], &x[s], &l[s], &r[s], std::min(bs, N - s)); if (ref.empty()) ref = l; double q = 0; for (int i = 0; i < N; ++i) q = std::max(q, (double)std::fabs(l[i] - ref[i])); if (q > 1e-6) { ++bad; printf("buffer %d changes the sound by %g\n", bs, q); } }
      printf("buffer sizes 1 to 513: same sound\n"); }
    printf(bad ? "FAILED %d\n" : "timing ok\n", bad); return bad ? 1 : 0;
}
