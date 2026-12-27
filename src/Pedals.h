/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
// The seven pedals. A harp has seven strings in every octave, C D E F G A B, and a pedal makes all strings of one name flat, natural or sharp.
// A scale is a way to set the pedals, as harpists do it: a scale with five tones leaves two strings that sound the same as their neighbour.
#pragma once
#include <array>
#include <cstdlib>
namespace pedals {
enum { MAJOR, MINOR, HARMONIC, DORIAN, PHRYGIAN, LYDIAN, MIXOLYDIAN, GYPSY, PENTA, PENTAMIN, WHOLE, DREAM, OWN, NKINDS };
inline constexpr const char *NAME[NKINDS] = { "MAJOR", "MINOR", "HARMONIC", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYD.", "GYPSY", "PENTA", "PENTA MIN", "WHOLE", "DREAM", "PEDALS" };
inline constexpr const char *LONG[NKINDS] = { "MAJOR", "MINOR", "HARMONIC MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "GYPSY MINOR", "PENTATONIC MAJOR", "PENTATONIC MINOR", "WHOLE TONES", "DREAM (four tones)", "MY PEDALS" };
inline constexpr unsigned TONES[NKINDS] = { 0xAB5, 0x5AD, 0x9AD, 0x6AD, 0x5AB, 0xAD5, 0x6B5, 0x9CD, 0x295, 0x4A9, 0x555, 0x249, 0 };
inline constexpr int OPEN[7] = { 0, 2, 4, 5, 7, 9, 11 }; // C D E F G A B
inline constexpr char LETTER[8] = "CDEFGAB";
using Set = std::array<int, 7>; // -1 flat, 0 natural, 1 sharp
inline unsigned turn(unsigned pcs, int by) { by = ((by % 12) + 12) % 12; return ((pcs << by) | (pcs >> (12 - by))) & 0xFFF; }
inline int pc(int letter, int acc) { return (OPEN[letter] + acc + 12) % 12; }
inline unsigned heard(const Set &s) { unsigned m = 0; for (int i = 0; i < 7; i++) m |= 1u << pc(i, s[(size_t)i]); return m; }
// the way a harpist would set them: every tone there, no string lower than the one before, few pedals moved, not flats and sharps at once
inline Set find(int root, int kind) {
    const unsigned want = turn(TONES[kind], root); Set best{}; int least = 1 << 30;
    for (int n = 0; n < 2187; n++) { Set s; int k = n; for (int i = 0; i < 7; i++) { s[(size_t)i] = k % 3 - 1; k /= 3; }
        const unsigned h = heard(s); if (h & ~want) continue; int cost = 0, flat = 0, sharp = 0, named = 9; for (int b = 0; b < 12; b++) if ((want & ~h) >> b & 1) cost += 10000;
        for (int i = 0; i < 7; i++) { const int a = s[(size_t)i], up = i < 6 ? OPEN[i + 1] + s[(size_t)i + 1] : 12 + s[0], d = up - OPEN[i] - a; if (d < 0) cost += 1000; flat += a < 0; sharp += a > 0; if (pc(i, a) == root) named = std::min(named, a == 0 ? 0 : a < 0 ? 1 : 2); }
        cost += 10 * (flat + sharp) + 25 * std::min(flat, sharp) + named + (sharp > flat ? 1 : 0); if (cost < least) { least = cost; best = s; } }
    return best; }
// every scale on every root, worked out once
struct Table { Set s[12][OWN]; Table() { for (int r = 0; r < 12; r++) for (int k = 0; k < OWN; k++) s[r][k] = find(r, k); } };
inline const Table &table() { static const Table t; return t; }
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
inline constexpr int WHITE[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 }, BELOW[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
struct String { bool on; int note, step; }; // step: which string, counted C D E .. from below, 7 an octave
// the tone of a string
inline int noteOf(const Set &s, int step) { const int o = floorDiv(step, 7), l = step - 7 * o; return 12 * o + OPEN[l] + s[(size_t)l]; }
// which string a key plays. white: the white keys are the strings, the black ones silent. Else every key takes the nearest string
inline String map(int key, bool scale, bool white, const Set &s) {
    const int o = floorDiv(key, 12), c = key - 12 * o; if (!scale) return { true, key, 7 * o + BELOW[c] };
    if (white) { if (WHITE[c] < 0) return { false, key, 0 }; const int st = 7 * o + WHITE[c]; return { true, noteOf(s, st), st }; }
    int best = 0, far = 99; for (int st = 7 * o - 2; st < 7 * o + 9; st++) { const int d = std::abs(noteOf(s, st) - key) * 4 + (st != 7 * o + BELOW[c] ? 1 : 0) + (noteOf(s, st) > key ? 1 : 0); if (d < far) { far = d; best = st; } } return { true, noteOf(s, best), best }; }
}
