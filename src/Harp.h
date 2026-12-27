/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
// The harp. Every string is a set of resonances measured on a concert harp (Concert.h) and is calculated note by note. No recordings.
// What makes it a harp and no piano: a finger lets go of the string, nothing dampens it but a hand, and every string nobody plays answers.
// What makes it no synthesizer: each string knows two real plucks and never gives the same one twice, and between the partials there is
// finger, wood and air.
#pragma once
#include <memory>
#include "../core/Modes.h"
namespace eb {
using namespace core;
constexpr int LO = 23, HI = 104, NK = HI - LO + 1, BLK = 32;
// one harp in numbers (tools/header.py)
struct Mode { float ratio, loss, lr, li, rr, ri, soft; short n; }; // against the ground tone, 1/s, level and phase left and right, dB a gentle finger loses here, partial
struct Short { float lr, li, rr, ri, soft; };
struct Take { short midi, gentle; int first, count; };            // one real pluck, taken apart
struct Data { int takes, shorts; const Mode *mode; const Short *start; const float *sf, *sl; const Take *take; const float (*partial)[24]; const float *band; const float (*breath)[12][7]; };
inline double rise(double f) { return 380 + .35 * f; }
#include "Concert.h"
#include "Folk.h"
inline constexpr float TRIM[2][2][NK] = { {
#include "Trim.h"
}, {
#include "TrimFolk.h"
} };
enum { CONCERT, CELTIC };
struct Voicing {
    float finger = 0;    // -1 the flesh of the fingertip .. +1 almost the nail
    float dynamic = 1;   // how far gentle and firm are apart
    float ring = 1;      // how long the strings sing
    float halo = 1;      // the answer of the other strings
    float air = 1;       // finger, wood and air between the tones
    float human = 1;     // no pluck like the one before
    float width = .8f;
};
// finger, wood and air: twelve bands of noise for the whole harp, as loud as all strings together ask for
class Breath { static constexpr int B = 12; struct Pole { float b0 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0; float run(float x) { const float y = b0 * (x - x2) - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } }; Pole p[B][2][2]; float now[B]{}, even[B]{}; unsigned s = 1; int calm = 0;
    float white() { s = s * 1664525u + 1013904223u; return (float)(int)s * (1 / 2147483648.f); }
public:
    float want[B]{}; // power
    void prepare(double fs, const float *band) { for (int b = 0; b < B; b++) { const double lo = band[b], hi = std::min((double)band[b + 1], fs * .46), f = std::sqrt(lo * hi), w = 2 * PI * f / fs, q = f / (hi - lo) * .8, al = std::sin(w) / 2 / q; for (auto &c : p[b]) for (auto &z : c) { z = Pole(); z.b0 = (float)(al / (1 + al)); z.a1 = (float)(-2 * std::cos(w) / (1 + al)); z.a2 = (float)((1 - al) / (1 + al)); }
            double e = 0; const int n = 24000; for (int i = 0; i < n; i++) { const float y = p[b][0][1].run(p[b][0][0].run(white())); if (i > 4000) e += y * y; } even[b] = (float)(1 / std::sqrt(e / (n - 4001) + 1e-12)); for (auto &z : p[b][0]) z.x1 = z.x2 = z.y1 = z.y2 = 0; now[b] = 0; } }
    void still() { for (int b = 0; b < B; b++) { for (auto &c : p[b]) for (auto &z : c) z.x1 = z.x2 = z.y1 = z.y2 = 0; now[b] = want[b] = 0; } }
    void run(float *L, float *R, int N) { float top = 0; for (int b = 0; b < B; b++) top = std::max(top, want[b]); if (top < 1e-13f) { if (++calm > 200) return; } else calm = 0;
        float a[BLK], c[BLK]; for (int j = 0; j < N; j++) { const float m = white() * .55f; a[j] = m + white() * .835f; c[j] = m + white() * .835f; } for (int b = 0; b < B; b++) { const float to = std::sqrt(want[b]) * even[b], d = (to - now[b]) / (float)N; if (to < 1e-7f && now[b] < 1e-7f) { now[b] = to; continue; } float g = now[b]; for (int j = 0; j < N; j++) { g += d; L[j] += g * p[b][0][1].run(p[b][0][0].run(a[j])); R[j] += g * p[b][1][1].run(p[b][1][0].run(c[j])); } now[b] = to; } }
};
class Harp {
    struct Pluck { StereoModes m; Onset at, rise; std::vector<float> soft, ssoft, first; std::vector<short> n; std::vector<int> order; int take = 0; bool on = false, bent = false; float age = 1; };
    struct String { Pluck p[2]; Modes open; float damp = 0, dampTo = 0; bool on = false, tuned = false; int wait = 0, last = 0; float v = 0, answer = 1, age = 9, level = 0, c = 0, lean[12]{}; int polls = 0; const float (*air)[7] = nullptr; float tune = 0, bend = 0, bendTo = 0, heard = 0, away = 0; };
    const Data *D = &concert::DATA; const float (*trim)[2][NK] = &TRIM[0]; std::unique_ptr<String[]> s{ new String[NK] }; Breath breath; Voicing vo; double fs = 48000; Rng dice; float toneE = 0, haloE = 0, haloG = 1; float lv[NK]{}; bool awake = false; int calm = 0;
    // the finger lands on a string that still sings and stops it before it lets go again
    static constexpr double LAND = .013; static constexpr float STOP = 330, RAMP = .0014f;
public:
    int only = -1; // for the tools: always this one of the two plucks
    void prepare(double rate, const Voicing &v = Voicing(), int which = CONCERT) { D = which == CELTIC ? &folk::DATA : &concert::DATA; trim = &TRIM[which]; fs = rate; vo = v; dice.s = 4711; breath.prepare(rate, D->band); toneE = haloE = 0; haloG = 1; std::fill(lv, lv + NK, 0.f); for (int i = 0; i < NK; i++) build(i); scale(0xFFF); }
    void setVoicing(const Voicing &v) { vo = v; }
    // silence at once, whatever stands in the numbers (the way back from a broken one). No memory is asked for: the audio thread calls it
    void still() { breath.still(); toneE = haloE = 0; haloG = 1; awake = false; calm = 0; std::fill(lv, lv + NK, 0.f);
        for (int i = 0; i < NK; i++) { String &q = s[i]; for (Pluck &k : q.p) { k.m.clear(); k.at.stop(); k.rise.stop(); k.on = false; k.bent = true; k.age = 1; } if (!std::isfinite(q.tune)) q.tune = 0; q.open.clear(); q.open.bend(std::exp2(q.tune / 12) - 1); q.on = false; q.wait = 0; q.damp = q.dampTo = q.bend = q.bendTo = q.heard = q.away = q.level = q.c = 0; q.answer = 1; q.age = 9; } }
    // the pedals: which of the twelve notes have a string (bit 0 = C). Only those answer
    void scale(unsigned pcs) { for (int i = 0; i < NK; i++) s[i].tuned = pcs >> ((LO + i) % 12) & 1; }
    // semitones away from the equal tuning: at rest at once, a ringing string is pulled there (a pedal, a finger behind the string)
    void tune(int m, float semis) { if (m < LO || m > HI) return; String &q = s[m - LO]; if (std::fabs(q.tune - semis) < 1e-5f) return; q.tune = semis; q.open.bend(std::exp2(semis / 12) - 1); }
    void bend(int m, float semis) { if (m >= LO && m <= HI) s[m - LO].bendTo = semis; }
    float level(int m) const { return lv[m - LO]; } bool alive() const { return awake; } float handOn(int m) const { return s[m - LO].dampTo; } int sounding() const { int n = 0; for (int i = 0; i < NK; i++) n += s[i].on; return n; }
    void pluck(int m, float v) { if (m < LO || m > HI) return; String &q = s[m - LO]; q.v = std::clamp(v, .01f, 1.f); if (q.on && lv[m - LO] > 1e-4f) { q.wait = std::max(1, (int)(LAND * fs)); q.dampTo = 1; } else { q.wait = 0; go(m - LO); } }
    // a fingertip that only brushes a string which goes on ringing
    void brush(int m, float v) { if (m < LO || m > HI) return; String &q = s[m - LO]; if (q.wait > 0) return; q.v = std::clamp(v, .01f, 1.f); go(m - LO); }
    // a hand laid on the string: soft, not at once
    void mute(int m, float how = .12f) { if (m >= LO && m <= HI) s[m - LO].dampTo = how; }
    void muteAll(float how = .12f) { for (int m = LO; m <= HI; m++) mute(m, how); }
    void render(float *L, float *R, int n) { while (n > 0) { int N = std::min(n, BLK); for (int i = 0; i < NK; i++) if (s[i].wait > 0) N = std::min(N, s[i].wait); part(L, R, N); for (int i = 0; i < NK; i++) if (s[i].wait > 0 && (s[i].wait -= N) <= 0) { s[i].wait = 0; go(i); } L += N; R += N; n -= N; } }
private:
    // the measured pluck nearest to this string, firm or gentle; where no gentle one is near, a firm one of the next string
    int nearest(int m, int gentle, int but = -1) const { int b = -1; for (int t = 0; t < D->takes; t++) if (D->take[t].gentle == gentle && t != but && (b < 0 || std::abs(D->take[t].midi - m) < std::abs(D->take[b].midi - m))) b = t; return b; }
    void build(int i) { String &q = s[i]; q = String(); const int m = LO + i, a = nearest(m, 0); int b = nearest(m, 1); if (std::abs(D->take[b].midi - m) > 4 || D->take[b].midi < 40) b = nearest(m, 0, a); make(q.p[0], m, a); make(q.p[1], m, b); q.age = 9;
        struct O { double f, l, e; }; std::vector<O> best; const auto &T = D->take[a]; const double f1 = hz(m); for (int x = 0; x < T.count; x++) { const auto &M = D->mode[T.first + x]; const double f = M.ratio * f1; if (!M.n || M.n > 7 || f > 3600) continue; const double e = (M.lr * M.lr + M.li * M.li + M.rr * M.rr + M.ri * M.ri) / (M.loss + 1); bool hit = false; for (auto &o : best) if (std::fabs(o.f / f - 1) < .03) { hit = true; if (e > o.e) o = { f, (double)M.loss, e }; } if (!hit) best.push_back({ f, (double)M.loss, e }); }
        Rng r; r.s = 77u * (unsigned)(m + 9); q.open.size((int)best.size()); for (size_t x = 0; x < best.size(); x++) { const double l = std::max(.5, best[x].l); q.open.set((int)x, fs, best[x].f, l, std::polar(1., PI * r()), 2 * l / fs * .9, STOP); } }
    void make(Pluck &q, int m, int t) { const auto &K = D->take[t]; q.take = t; Rng r; r.s = 9176u * (unsigned)(m + 3) + 5; for (int a = 0; a < 5; a++) r(); const bool own = K.midi == m; const double f1 = hz(m) * std::pow(2, 1.3 * r() / 1200), up = hz(m) / hz(K.midi);
        std::vector<int> use; for (int a = 0; a < K.count; a++) if (D->mode[K.first + a].ratio * f1 < fs * .42) use.push_back(K.first + a);
        float shade[64]{}; { // between two measured strings the colour goes over from one to the other; and a string that stands out among its neighbours leans towards them
            int lo = t, hi = t; while (lo > 0 && D->take[lo - 1].gentle == K.gentle) lo--; while (hi + 1 < D->takes && D->take[hi + 1].gentle == K.gentle) hi++;
            const int o = std::clamp(t + (m < K.midi ? -1 : m > K.midi ? 1 : 0), lo, hi); const float x = o == t ? 0.f : std::min(1.f, std::fabs((m - K.midi) / (float)(D->take[o].midi - K.midi)));
            for (int n = 1; n < 25; n++) { auto calm = [&](int c) { return D->partial[c][n - 1] * .6f + (D->partial[std::max(lo, c - 1)][n - 1] + D->partial[std::min(hi, c + 1)][n - 1]) * .2f; }; shade[n] = std::clamp((o == t ? calm(t) : calm(t) * (1 - x) + calm(o) * x) - D->partial[t][n - 1], -9.f, 7.f) + (own ? 0.f : (float)(.8 * r())); } }
        struct C { cplx l, r; double f, loss; }; std::vector<C> amp(use.size()); q.m.size((int)use.size()); q.soft.resize(use.size()); q.n.resize(use.size());
        for (size_t a = 0; a < use.size(); a++) { const auto &M = D->mode[use[a]]; const double f = M.ratio * f1 * (M.n || own ? 1 : 1 + .004 * r()), loss = M.loss * std::sqrt(up) * (own ? 1 : 1 + .08 * r()), g = std::pow(10, shade[std::min<int>(M.n, 63)] / 20); amp[a] = { cplx(M.lr, M.li) * g, cplx(M.rr, M.ri) * g, f, loss + rise(f) }; q.m.set2((int)a, fs, f, loss, amp[a].l, amp[a].r, STOP * (.6 + f / 2500)); q.soft[a] = M.soft; q.n[a] = M.n; }
        // each resonance begins at zero together with a companion that is gone after a few milliseconds: however a pluck leans, nothing jumps
        q.order.resize(amp.size()); for (size_t a = 0; a < amp.size(); a++) q.order[a] = (int)a; std::sort(q.order.begin(), q.order.end(), [&](int a, int b) { return amp[(size_t)a].loss < amp[(size_t)b].loss; }); q.rise.size((int)amp.size(), fs); q.first.resize(amp.size() * 4);
        for (size_t a = 0; a < amp.size(); a++) { const C &x = amp[(size_t)q.order[a]]; q.rise.set((int)a, x.f, x.loss); q.first[a * 4] = -(float)x.l.real(); q.first[a * 4 + 1] = -(float)x.l.imag(); q.first[a * 4 + 2] = -(float)x.r.real(); q.first[a * 4 + 3] = -(float)x.r.imag(); }
        q.at.size(D->shorts, fs); q.ssoft.resize((size_t)D->shorts); for (int a = 0; a < D->shorts; a++) { q.at.set(a, std::min(fs * .46, D->sf[a] * up), D->sl[a] * up); q.ssoft[(size_t)a] = D->start[t * D->shorts + a].soft; } }
    // the higher the string, the rounder a firm finger stays: glass hurts
    static float round(int m) { const float x = std::clamp((m - 62) / 26.f, 0.f, 1.f); return x * x * (3 - 2 * x); }
    void go(int i) { awake = true; calm = 0; String &z = s[i]; const int m = LO + i; const float v = z.v, h = vo.human; z.damp = z.dampTo = 0; const float firm = std::pow(v, .8f); // 0 gentle .. 1 firm: the colour
        const float up = round(m); float c = 1 - firm * (1 - .45f * up) - .35f * vo.finger + .10f * h * (float)dice(); c = std::clamp(c, -.15f, 1.35f);
        // which of the two real plucks: rather the firm one for a firm hand, but seldom the same one again
        const float free = std::min(1.f, h); int w = only; if (w < 0) w = .5f + .5f * free * (float)dice() < std::clamp(.15f + .7f * c + free * (z.last ? -.22f : .22f), .05f, .95f); z.last = w; Pluck &q = z.p[w]; const float base = D->take[q.take].gentle, d = c - base;
        const float gain = std::pow(10.f, ((*trim)[w][i] + 34 * std::log10(.22f + .78f * v) * vo.dynamic + .8f * h * (float)dice()) / 20);
        // where the finger meets the string: a little higher or lower each time, so the partials lean differently; and each resonance takes its own share
        const float p1 = 3.14159f * (float)dice(), p2 = 3.14159f * (float)dice(), w1 = .7f + .3f * (float)dice(), w2 = 1.9f + .5f * (float)dice(), top = 1.2f * h * (float)dice();
        float lean[64]; for (int n = 0; n < 64; n++) lean[n] = n ? h * std::min(1.f, .35f + n * .12f) * (1.1f * std::sin(w1 * n + p1) + .9f * std::sin(w2 * n + p2)) + top * std::min(1.f, n / 12.f) : 0.f;
        for (int a = 0; a < q.m.n; a++) q.m.in[(size_t)a] = gain * std::pow(10.f, (q.soft[(size_t)a] * d + lean[std::min<int>(q.n[(size_t)a], 63)] + 1.5f * h * (float)dice()) * .05f);
        q.m.strike(); for (int a = 0; a < q.m.n; a++) { const float g = q.m.in[(size_t)q.order[(size_t)a]], *f = &q.first[(size_t)a * 4]; q.rise.add(a, f[0] * g, f[1] * g, f[2] * g, f[3] * g); } q.rise.start(); q.at.stop(); const Short *S = D->start + q.take * D->shorts;
        for (int a = 0; a < q.at.n; a++) { const float g = gain * std::pow(10.f, q.ssoft[(size_t)a] * d * .05f); q.at.add(a, S[a].lr * g, S[a].li * g, S[a].rr * g, S[a].ri * g); }
        z.bend = z.bendTo; { const float by = std::exp2((z.tune + z.bend) / 12) - 1; if (by != 0 || q.bent) q.m.bend(by); q.bent = by != 0; z.heard = by; } z.air = D->breath[q.take]; z.c = d; for (float &x : z.lean) x = 1.6f * h * (float)dice(); z.level = gain; z.age = 0; q.at.start(); q.age = 0; q.on = z.on = true; z.answer = 0; lv[i] = 1; }
    void blow(String &q, float dt, int N) { if (q.age > 3) return; static constexpr float MID[6] = { .004f, .016f, .045f, .12f, .30f, .75f }; const float t = q.age + .5f * N * dt, open = std::min(1.f, t / .002f); int a = 0; while (a < 4 && t > MID[a + 1]) a++; const float x = std::log(std::max(t, MID[0]) / MID[a]) / std::log(MID[a + 1] / MID[a]), lay = std::max(0.f, 1 - 3 * q.damp), g = q.level * q.level * open * open * lay * lay * vo.air * vo.air;
        for (int b = 0; b < 12; b++) { const float *y = q.air[b], db = y[a] + (y[a + 1] - y[a]) * x + y[6] * q.c + q.lean[b]; if (db > -120) breath.want[b] += g * std::pow(10.f, .1f * db); } q.age += N * dt; }
    void part(float *L, float *R, int N) { std::fill(L, L + N, 0.f); std::fill(R, R + N, 0.f); if (!awake) return; const float dt = (float)(1 / fs), soft = 1 - std::exp(-(float)N * dt / .006f); float hl[BLK]{}, hr[BLK]{}, all[BLK]; std::fill(breath.want, breath.want + 12, 0.f);
        for (int i = 0; i < NK; i++) { String &z = s[i]; z.damp += (z.dampTo - z.damp) * soft; if (!z.on) { if (z.wait == 0 && z.dampTo > 0 && (z.away += N * dt) > .4f) z.dampTo = z.away = 0; continue; } z.away = 0; blow(z, dt, N); { z.bend += (z.bendTo - z.bend) * std::min(1.f, N * dt / .004f); if (std::fabs(z.bendTo - z.bend) < 1e-4f) z.bend = z.bendTo; const float by = std::exp2((z.tune + z.bend) / 12) - 1; if (by != z.heard) { z.heard = by; for (Pluck &q : z.p) if (q.on) { q.m.bend(by); q.bent = true; } } } float d = z.damp; if (vo.ring < .999f) d = std::max(d, (1 - vo.ring) * .02f); const bool look = ++z.polls % 16 == 0; float en = 0;
            for (Pluck &q : z.p) { if (!q.on) continue; q.m.run2(nullptr, L, R, N, d, dt); if (q.at.on()) { if (q.age < RAMP) { float l[BLK]{}, r[BLK]{}; q.at.run(l, r, N); for (int j = 0; j < N; j++) { const float x = std::sin(std::min(1.f, (q.age + j * dt) / RAMP) * 1.5707963f); L[j] += l[j] * x * x; R[j] += r[j] * x * x; } q.age += N * dt; } else q.at.run(L, R, N); } if (q.rise.on()) q.rise.run(L, R, N); if (look) { const float e = q.m.energy(); en += e; if (e < 1e-12f && !q.at.on()) { q.on = false; q.m.clear(); } } }
            if (look) { lv[i] = std::sqrt(en); if (!z.p[0].on && !z.p[1].on) { z.on = false; lv[i] = 0; if (z.wait == 0) z.dampTo = 0; } } }
        breath.run(L, R, N);
        for (int j = 0; j < N; j++) all[j] = .5f * (L[j] + R[j]);
        for (int i = 0; i < NK; i++) { String &q = s[i]; if (!q.tuned) continue; q.answer += ((q.on ? .25f : 1.f) - q.answer) * soft * .05f; float d[BLK]; for (int j = 0; j < N; j++) d[j] = all[j] * q.answer; const float pan = std::clamp((i - 40) / 60.f, -.6f, .6f); float o[BLK]{}; q.open.run(d, o, N, q.dampTo, dt); for (int j = 0; j < N; j++) { hl[j] += o[j] * (1 - pan); hr[j] += o[j] * (1 + pan); } }
        // however many notes meet, the answer stays a veil behind them
        float a = 0, b = 0; for (int j = 0; j < N; j++) { a += L[j] * L[j] + R[j] * R[j]; b += hl[j] * hl[j] + hr[j] * hr[j]; } const float ks = 1 - std::exp(-(float)N * dt / .08f), kt = a / N > toneE ? ks : 1 - std::exp(-(float)N * dt / .4f); toneE += (a / N - toneE) * kt; haloE += (b / N - haloE) * ks;
        const float most = .12f * vo.halo, want = haloE > 1e-13f ? std::min(1.f, most * std::sqrt(toneE / haloE)) : 1.f, from = haloG; haloG += (want - haloG) * ks; for (int j = 0; j < N; j++) { const float g = (from + (haloG - from) * (float)(j + 1) / (float)N) * std::min(1.f, vo.halo); L[j] += hl[j] * g; R[j] += hr[j] * g; }
        { bool busy = false; for (int i = 0; i < NK && !busy; i++) busy = s[i].on || s[i].wait > 0; calm = busy || b / N > 1e-12f ? 0 : calm + N; if (calm > fs * .5) { awake = false; for (int i = 0; i < NK; i++) s[i].open.clear(); } }
        for (int j = 0; j < N; j++) { const float mid = .5f * (L[j] + R[j]), side = .5f * (R[j] - L[j]) * vo.width; L[j] = mid - side; R[j] = mid + side; } }
};
}
