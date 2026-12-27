/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
// The harp. Every string is a set of resonances measured on a concert harp (Concert.h) and is calculated note by note. No recordings.
// What makes it a harp and no piano: a finger lets go of the string, nothing dampens it but a hand, and every string nobody plays answers.
#pragma once
#include <memory>
#include "../core/Modes.h"
namespace eb {
using namespace core;
constexpr int LO = 23, HI = 104, NK = HI - LO + 1, BLK = 32;
#include "Concert.h"
inline constexpr float TRIM[] = {
#include "Trim.h"
};
struct Voicing {
    float finger = 0;    // -1 the flesh of the fingertip .. +1 almost the nail
    float dynamic = 1;   // how far gentle and firm are apart
    float ring = 1;      // how long the strings sing
    float halo = 1;      // the answer of the other strings
    float human = 1;     // no pluck like the one before
    float width = .8f;
};
class Harp {
    struct String { StereoModes m; Modes open; Onset at, rise; std::vector<float> soft, ssoft, level; std::vector<short> n; std::vector<int> order; std::vector<float> first; const concert::Key *k = nullptr; float damp = 0, dampTo = 0; bool on = false, tuned = false, held = false; int wait = 0; float v = 0; int polls = 0; float answer = 1, age = 1; };
    std::unique_ptr<String[]> s{ new String[NK] }; Voicing vo; double fs = 48000; Rng dice; float toneE = 0, haloE = 0, haloG = 1; float lv[NK]{};
    // the finger lands on a string that still sings and stops it before it lets go again
    static constexpr double LAND = .013; static constexpr float STOP = 330, RAMP = .0014f;
public:
    void prepare(double rate, const Voicing &v = Voicing()) { fs = rate; vo = v; dice.s = 4711; for (int i = 0; i < NK; i++) build(i); scale(0xFFF); }
    void setVoicing(const Voicing &v) { vo = v; }
    // the pedals: which of the twelve notes have a string (bit 0 = C). Only those answer
    void scale(unsigned pcs) { for (int i = 0; i < NK; i++) s[i].tuned = pcs >> ((LO + i) % 12) & 1; }
    float level(int m) const { return lv[m - LO]; } int sounding() const { int n = 0; for (int i = 0; i < NK; i++) n += s[i].on; return n; }
    void pluck(int m, float v) { if (m < LO || m > HI) return; String &q = s[m - LO]; q.v = std::clamp(v, .01f, 1.f); q.held = true; if (q.on && lv[m - LO] > 1e-4f) { q.wait = std::max(1, (int)(LAND * fs)); q.dampTo = 1; } else { q.wait = 0; go(m - LO); } }
    // a hand laid on the string: soft, not at once
    void mute(int m, float how = .12f) { if (m >= LO && m <= HI) { s[m - LO].held = false; s[m - LO].dampTo = how; } }
    void muteAll(float how = .12f) { for (int m = LO; m <= HI; m++) mute(m, how); }
    void render(float *L, float *R, int n) { while (n > 0) { int N = std::min(n, BLK); for (int i = 0; i < NK; i++) if (s[i].wait > 0) N = std::min(N, s[i].wait); part(L, R, N); for (int i = 0; i < NK; i++) if (s[i].wait > 0 && (s[i].wait -= N) <= 0) { s[i].wait = 0; go(i); } L += N; R += N; n -= N; } }
private:
    void build(int i) { String &q = s[i]; q = String(); const int m = LO + i; const concert::Key *k = concert::KEY; for (const auto &x : concert::KEY) if (std::abs(x.midi - m) < std::abs(k->midi - m)) k = &x; q.k = k;
        Rng r; r.s = 9176u * (unsigned)(m + 3) + 5; for (int a = 0; a < 5; a++) r(); const bool own = k->midi == m; const double f1 = hz(m) * std::pow(2, 1.3 * r() / 1200), up = hz(m) / hz(k->midi);
        std::vector<int> use; for (int a = 0; a < k->count; a++) if (concert::MODE[k->first + a].ratio * f1 < fs * .42) use.push_back(k->first + a);
        q.m.size((int)use.size()); q.level.assign(use.size(), 1.f); q.soft.resize(use.size()); q.n.resize(use.size()); float shade[64]{}; { // between two measured strings the colour goes over from one to the other; and a string that stands out among its neighbours leans towards them
            const int at = (int)(k - concert::KEY), last = (int)(sizeof concert::KEY / sizeof *concert::KEY) - 1; const auto &A = concert::KEY[at]; const int o = std::clamp(at + (m < k->midi ? -1 : m > k->midi ? 1 : 0), 0, last), u = std::max(0, at - 1), w = std::min(last, at + 1); const float x = o == at ? 0.f : std::fabs((m - A.midi) / (float)(concert::KEY[o].midi - A.midi));
            for (int n = 1; n < 25; n++) { const float mine = concert::PARTIAL[at][n - 1]; auto calm = [&](int q) { const float a = concert::PARTIAL[std::max(0, q - 1)][n - 1], b = concert::PARTIAL[q][n - 1], c = concert::PARTIAL[std::min(last, q + 1)][n - 1]; return b * .6f + (a + c) * .2f; }; (void)u; (void)w; shade[n] = std::clamp((o == at ? calm(at) : calm(at) * (1 - x) + calm(o) * x) - mine, -9.f, 7.f) + (own ? 0.f : (float)(.8 * r())); } }
        // between two measured strings: what belongs to the string moves with it, what belongs to the wood stays where it is
        struct C { cplx l, r; double f, loss; }; std::vector<C> amp(use.size()); struct O { double f, l, a, b; }; std::vector<O> best;
        for (size_t a = 0; a < use.size(); a++) { const auto &M = concert::MODE[use[a]]; const double f = M.n ? M.ratio * f1 : M.ratio * f1 * (own ? 1 : 1 + .004 * r()), g = std::pow(10, shade[std::min<int>(M.n, 63)] / 20); q.m.set2((int)a, fs, f, M.loss * std::sqrt(up) * (own ? 1 : 1 + .08 * r()), cplx(M.lr, M.li) * g, cplx(M.rr, M.ri) * g, STOP * (.6 + f / 2500)); amp[a] = { cplx(M.lr, M.li) * g, cplx(M.rr, M.ri) * g, f, M.loss * std::sqrt(up) + concert::rise(f) }; q.soft[a] = M.soft; q.n[a] = M.n;
            if (M.n && M.n <= 7 && f < 3600) { const double A = std::hypot(M.lr, M.li), B = std::hypot(M.rr, M.ri), e = (A * A + B * B) / (M.loss + 1); bool hit = false; for (auto &o : best) if (std::fabs(o.f / f - 1) < .03) { hit = true; if (e > o.b) { o = { f, (double)M.loss, A / (A + B + 1e-9), e }; } } if (!hit) best.push_back({ f, (double)M.loss, A / (A + B + 1e-9), e }); } }
        q.open.size((int)best.size()); for (size_t a = 0; a < best.size(); a++) { const auto &o = best[a]; const double l = std::max(.5, o.l); q.open.set((int)a, fs, o.f, l, std::polar(1., PI * r()), 2 * l / fs * .9, STOP); }
        // each resonance begins at zero together with a companion that is gone after a few milliseconds: however a pluck leans, nothing jumps
        q.order.resize(amp.size()); for (size_t a = 0; a < amp.size(); a++) q.order[a] = (int)a; std::sort(q.order.begin(), q.order.end(), [&](int a, int b) { return amp[(size_t)a].loss < amp[(size_t)b].loss; }); q.rise.size((int)amp.size(), fs); q.first.resize(amp.size() * 4);
        for (size_t a = 0; a < amp.size(); a++) { const C &x = amp[(size_t)q.order[a]]; q.rise.set((int)a, x.f, x.loss); q.first[a * 4] = -(float)x.l.real(); q.first[a * 4 + 1] = -(float)x.l.imag(); q.first[a * 4 + 2] = -(float)x.r.real(); q.first[a * 4 + 3] = -(float)x.r.imag(); }
        q.at.size(concert::SHORTS, fs); q.ssoft.resize((size_t)concert::SHORTS); const int first = (int)(k - concert::KEY) * concert::SHORTS; for (int a = 0; a < concert::SHORTS; a++) { q.at.set(a, std::min(fs * .46, concert::SF[a] * up), concert::SL[a] * up); q.ssoft[(size_t)a] = concert::SHORT[first + a].soft; } }
    // the higher the string, the rounder a firm finger stays: glass hurts
    static float round(int m) { const float x = std::clamp((m - 62) / 26.f, 0.f, 1.f); return x * x * (3 - 2 * x); }
    void go(int i) { String &q = s[i]; const int m = LO + i; const float v = q.v, h = vo.human; q.damp = q.dampTo = 0; const float firm = std::pow(v, .8f); // 0 gentle .. 1 firm: the colour
        const float up = round(m); float c = 1 - firm * (1 - .45f * up) - .35f * vo.finger + .10f * h * (float)dice(); c = std::clamp(c, -.15f, 1.35f);
        const float gain = std::pow(10.f, (TRIM[i] + 34 * std::log10(.22f + .78f * v) * vo.dynamic + .8f * h * (float)dice()) / 20);
        // where the finger meets the string: a little higher or lower each time, so the partials lean differently
        const float p1 = 3.14159f * (float)dice(), p2 = 3.14159f * (float)dice(), w1 = .7f + .3f * (float)dice(), w2 = 1.9f + .5f * (float)dice(), top = 1.2f * h * (float)dice();
        float lean[64]; for (int n = 0; n < 64; n++) lean[n] = n ? h * std::min(1.f, .35f + n * .12f) * (1.1f * std::sin(w1 * n + p1) + .9f * std::sin(w2 * n + p2)) + top * std::min(1.f, n / 12.f) : 0.f;
        for (int a = 0; a < q.m.n; a++) q.m.in[(size_t)a] = gain * std::pow(10.f, (q.soft[(size_t)a] * c + lean[std::min<int>(q.n[(size_t)a], 63)]) * .05f);
        q.m.strike(); for (int a = 0; a < q.m.n; a++) { const float g = q.m.in[(size_t)q.order[(size_t)a]], *w = &q.first[(size_t)a * 4]; q.rise.add(a, w[0] * g, w[1] * g, w[2] * g, w[3] * g); } q.rise.start(); q.at.stop(); const concert::Short *S = concert::SHORT + (q.k - concert::KEY) * concert::SHORTS;
        for (int a = 0; a < q.at.n; a++) { const float g = gain * std::pow(10.f, q.ssoft[(size_t)a] * c * .05f); q.at.add(a, S[a].lr * g, S[a].li * g, S[a].rr * g, S[a].ri * g); }
        q.at.start(); q.age = 0; q.on = true; q.answer = 0; lv[i] = 1; }
    void part(float *L, float *R, int N) { std::fill(L, L + N, 0.f); std::fill(R, R + N, 0.f); const float dt = (float)(1 / fs), soft = 1 - std::exp(-(float)N * dt / .006f); float hl[BLK]{}, hr[BLK]{}, all[BLK];
        for (int i = 0; i < NK; i++) { String &q = s[i]; q.damp += (q.dampTo - q.damp) * soft; if (!q.on) continue; float d = q.damp; if (vo.ring < .999f) d = std::max(d, (1 - vo.ring) * .02f); q.m.run2(nullptr, L, R, N, d, dt); if (q.at.on()) { if (q.age < RAMP) { float l[BLK]{}, r[BLK]{}; q.at.run(l, r, N); for (int j = 0; j < N; j++) { const float x = std::sin(std::min(1.f, (q.age + j * dt) / RAMP) * 1.5707963f); L[j] += l[j] * x * x; R[j] += r[j] * x * x; } q.age += N * dt; } else q.at.run(L, R, N); } if (q.rise.on()) q.rise.run(L, R, N); if (++q.polls % 16 == 0) { const float e = q.m.energy(); lv[i] = std::sqrt(e); if (e < 1e-12f && !q.at.on()) { q.on = false; q.m.clear(); lv[i] = 0; } } }
        for (int j = 0; j < N; j++) all[j] = .5f * (L[j] + R[j]);
        for (int i = 0; i < NK; i++) { String &q = s[i]; if (!q.tuned) continue; q.answer += ((q.on ? .25f : 1.f) - q.answer) * soft * .05f; float d[BLK]; for (int j = 0; j < N; j++) d[j] = all[j] * q.answer; const float pan = std::clamp((i - 40) / 60.f, -.6f, .6f); float o[BLK]{}; q.open.run(d, o, N, q.dampTo, dt); for (int j = 0; j < N; j++) { hl[j] += o[j] * (1 - pan); hr[j] += o[j] * (1 + pan); } }
        // however many notes meet, the answer stays a veil behind them
        float a = 0, b = 0; for (int j = 0; j < N; j++) { a += L[j] * L[j] + R[j] * R[j]; b += hl[j] * hl[j] + hr[j] * hr[j]; } const float ks = 1 - std::exp(-(float)N * dt / .08f), kt = a / N > toneE ? ks : 1 - std::exp(-(float)N * dt / .4f); toneE += (a / N - toneE) * kt; haloE += (b / N - haloE) * ks;
        const float most = .10f * vo.halo, want = haloE > 1e-13f ? std::min(1.f, most * std::sqrt(toneE / haloE)) : 1.f, from = haloG; haloG += (want - haloG) * ks; for (int j = 0; j < N; j++) { const float g = (from + (haloG - from) * (float)(j + 1) / (float)N) * std::min(1.f, vo.halo); L[j] += hl[j] * g; R[j] += hr[j] * g; }
        for (int j = 0; j < N; j++) { const float mid = .5f * (L[j] + R[j]), side = .5f * (R[j] - L[j]) * vo.width; L[j] = mid - side; R[j] = mid + side; } }
};
}
