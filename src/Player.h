/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
// Everything between the strings and the loudspeaker: the stage, the hall, warmth, the tape, the guard. The plugin and the tools play the same.
#pragma once
#include "../core/Room.h"
#include "Harp.h"
#include "Tape.h"
namespace eb {
struct Settings { float level = .60f, stage = .4f, hall = .20f, hallTime = 2.4f, hallTone = .34f, warm = 0, tape = 0; }; // warm -1 .. +1
class Player { Harp harp[2]; int which = CONCERT; core::Stage stage; core::Reverb hall; core::Guard guard; Tape tape; Settings s; double fs = 48000; float mx[4]{}, lo[2]{}, hi[2]{}, second[2][256]; int quiet = 1 << 30;
public:
    int latency() const { return guard.n + Tape::LAG; }
    Harp &strings() { return harp[which]; } Harp &strings(int w) { return harp[w]; }
    void choose(int w) { which = w; } int chosen() const { return which; } // what still rings on the other harp rings on
    void prepare(double rate, const Voicing &v, const Settings &q) { fs = rate; s = q; for (int i = 0; i < 2; i++) harp[i].prepare(rate, v, i); stage.prepare(rate, 12, 18, 8); hall.prepare(rate); guard.prepare(rate); tape.prepare((float)rate); tape.set(q.tape); tape.amt = tape.to; tape.tune();
        mx[0] = s.level; mx[1] = s.stage; mx[2] = s.hall; mx[3] = s.warm; lo[0] = lo[1] = hi[0] = hi[1] = 0; for (int i = 0; i < 400; i++) hall.set(s.hallTime, s.hallTone); }
    // silence at once, without asking for memory
    void still() { for (auto &h : harp) h.still(); stage.still(); hall.reset(); guard.reset(); tape.prepare((float)fs); tape.set(s.tape); tape.amt = tape.to; tape.tune(); lo[0] = lo[1] = hi[0] = hi[1] = 0; mx[0] = s.level; mx[1] = s.stage; mx[2] = s.hall; mx[3] = s.warm; }
    void voice(const Voicing &v) { for (auto &h : harp) h.setVoicing(v); }
    void set(const Settings &q) { s = q; hall.set(q.hallTime, q.hallTone); tape.set(q.tape); }
    void render(float *L, float *R, int n) { while (n > 0) { const int k = std::min(n, 256); part(L, R, k); L += k; R += k; n -= k; } }
private:
    void part(float *L, float *R, int n) { harp[which].render(L, R, n); if (harp[1 - which].alive()) { harp[1 - which].render(second[0], second[1], n); for (int j = 0; j < n; j++) { L[j] += second[0][j]; R[j] += second[1][j]; } }
        const float g = (float)(20 / fs), kl = 1 - std::exp(-(float)(2 * core::PI * 260 / fs)), kh = 1 - std::exp(-(float)(2 * core::PI * 3000 / fs)); mx[3] += (s.warm - mx[3]) * std::min(1.f, g * (float)n); const float gl = std::pow(10.f, .25f * mx[3]) - 1, gh = std::pow(10.f, -.35f * mx[3]);
        for (int j = 0; j < n; j++) { mx[0] += (s.level - mx[0]) * g; mx[1] += (s.stage - mx[1]) * g; mx[2] += (s.hall - mx[2]) * g; const float x[2] = { L[j], R[j] }; float e[2], in[2], y[2], z[2]; stage.run(x, e); for (int c = 0; c < 2; c++) in[c] = x[c] * .5f + e[c] * .6f; hall.run(in, y);
            for (int c = 0; c < 2; c++) { float q = x[c] + mx[1] * e[c] + mx[2] * y[c]; lo[c] += (q - lo[c]) * kl; hi[c] += (q - hi[c]) * kh; q = hi[c] + (q - hi[c]) * gh + lo[c] * gl; z[c] = q * mx[0]; }
            tape.run(z[0], z[1]); guard.run(z, std::max(std::fabs(z[0]), std::fabs(z[1]))); L[j] = z[0]; R[j] = z[1]; } }
};
}
