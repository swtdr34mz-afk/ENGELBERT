/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
// Everything between the strings and the loudspeaker: the stage, the hall, the guard. The plugin and the tools play the same.
#pragma once
#include "../core/Room.h"
#include "Harp.h"
namespace eb {
struct Settings { float level = .60f, stage = .4f, hall = .20f, hallTime = 2.4f, hallTone = .34f; };
class Player { Harp harp; core::Stage stage; core::Reverb hall; core::Guard guard; Settings s; double fs = 48000; float mx[3]{};
public:
    Harp &strings() { return harp; }
    void prepare(double rate, const Voicing &v, const Settings &q) { fs = rate; s = q; harp.prepare(rate, v); stage.prepare(rate, 12, 18, 8); hall.prepare(rate); guard.prepare(rate); mx[0] = s.level; mx[1] = s.stage; mx[2] = s.hall; for (int i = 0; i < 400; i++) hall.set(s.hallTime, s.hallTone); }
    void set(const Settings &q) { s = q; hall.set(q.hallTime, q.hallTone); }
    void render(float *L, float *R, int n) { harp.render(L, R, n); const float g = (float)(20 / fs); for (int j = 0; j < n; j++) { mx[0] += (s.level - mx[0]) * g; mx[1] += (s.stage - mx[1]) * g; mx[2] += (s.hall - mx[2]) * g; const float x[2] = { L[j], R[j] }; float e[2], in[2], y[2], z[2]; stage.run(x, e); for (int c = 0; c < 2; c++) in[c] = x[c] * .5f + e[c] * .6f; hall.run(in, y); for (int c = 0; c < 2; c++) z[c] = (x[c] + mx[1] * e[c] + mx[2] * y[c]) * mx[0]; guard.run(z, std::max(std::fabs(z[0]), std::fabs(z[1]))); L[j] = z[0]; R[j] = z[1]; } }
};
}
