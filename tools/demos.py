"""plays the listening example with a built tools/render.cpp: python3 tools/demos.py RENDER OUT.wav [name=value ...]"""
import random, subprocess, sys, numpy as np, soundfile as sf
N = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
def k(s):
    if not isinstance(s, str): return s
    m = N[s[0]]; r = s[1:]
    while r[0] in '#b': m += 1 if r[0] == '#' else -1; r = r[1:]
    return m + 12 * (int(r) + 1)
EB = [3, 5, 7, 8, 10, 0, 2] # the pedals: E flat major
class Song:
    def __init__(s, seed): s.e = [(0, 2, sum(1 << p for p in EB), 0)]; s.r = random.Random(seed); s.end = 0
    def n(s, t, key, v, loose=.007): t = max(0, t + s.r.gauss(0, loose)); s.e.append((t, 1, k(key), min(1, max(.04, v * (1 + s.r.gauss(0, .06)))))); s.end = max(s.end, t)
    def roll(s, t, keys, v, w=.045, top=1.15): # from below, never evenly, the last string sings
        for i, q in enumerate(keys): s.n(t, q, v * (top if i == len(keys) - 1 else .92 if i % 2 else 1), .003); t += w * s.r.uniform(.7, 1.35)
        return t
    def gliss(s, t, a, b, T, v0, v1): # a finger over the strings: it leans in, hurries, lets go
        a, b = k(a), k(b); K = [m for m in range(min(a, b), max(a, b) + 1) if m % 12 in EB]; K = K if b > a else K[::-1]; n = len(K)
        for i, m in enumerate(K): x = i / (n - 1); s.n(t + T * (x + .07 * np.sin(2 * np.pi * x) * .8), m, (v0 + (v1 - v0) * x) * (.86 + .14 * np.sin(np.pi * x)), .0035)
        return t + T
    def hush(s, t, how=.12): s.e.append((t, 3, 0, how))
def example():
    s = Song(4); t = .3; mark = {}
    mark['single strings'] = t
    for q in ['Eb2', 'Bb2', 'G3', 'Eb4', 'Bb4', 'G5', 'Eb6']: s.n(t, q, .62, 0); t += 1.25
    for v in (.15, .4, .7, 1): s.n(t, 'Bb3', v, 0); t += .8
    t += .9; s.hush(t - .25, .10); mark['together'] = t; b = .36
    bars = [('Eb2', 'Bb2 G3 Bb3 Eb4 G4 Bb4', 'D5 - G5 F5'), ('C2', 'G2 Eb3 G3 C4 Eb4 G4', 'Eb5 - - D5'), ('Ab1', 'Eb2 C3 Eb3 Ab3 C4 Eb4', 'C5 - Eb5 G5'), ('Bb1', 'F2 D3 F3 Ab3 D4 F4', 'F5 - - -')]
    for i, (bass, arp, mel) in enumerate(bars * 2):
        w = b * (.98 if i < 4 else .9) * (1.06 if i == 7 else 1); v = [.42, .40, .46, .44, .54, .52, .62, .60][i]; s.n(t, bass, v * 1.15)
        if i > 3: s.n(t + .02, k(bass) + 12, v * .8)
        for j, q in enumerate(arp.split()): s.n(t + (j + 1) * w / 2 * 1.0, q, v * (.70 + .05 * j), .010)
        for j, q in enumerate(mel.split()):
            if q != '-': s.n(t + (j * 1.0) * w + .012, q, min(1, v * 1.28), .009); i > 3 and j == 0 and s.n(t + j * w - .03, k(q) - 5 if (k(q) - 5) % 12 in EB else k(q) - 7, v * .7)
        t += 4 * w
    mark['glissando'] = t; s.n(t, 'Eb2', .8); s.n(t + .02, 'Eb1', .7); t = s.gliss(t + .15, 'Eb3', 'Eb6', 1.35, .42, .62); t = s.gliss(t + .10, 'D6', 'G3', 1.5, .5, .34); t = s.gliss(t + .06, 'Ab3', 'G6', 1.15, .45, .7); t += .5
    mark['the low strings'] = t; s.hush(t - .02, .05)
    for i, (q, v) in enumerate([('Ab1', .8), ('Bb1', .85), ('C2', .9), ('G1', 1), ('Ab1', 1), ('Eb1', 1)]): s.n(t, q, v, .004); s.n(t + .012, k(q) + 12, v * .85, .004); t += .95 if i < 5 else 1.7
    s.roll(t, ['Bb2', 'G3', 'Bb3', 'Eb4', 'G4', 'D5', 'G5'], .42, .085); s.n(t + 2.1, 'Bb5', .3); s.n(t + 2.95, 'Eb6', .22); s.end = t + 2.95; return s, mark
if __name__ == '__main__':
    s, mark = example(); open('/tmp/ev.txt', 'w').write(''.join('%.4f %d %d %.3f\n' % e for e in s.e)); print(*('%s %.1f' % (a, b) for a, b in mark.items()), sep=', ')
    print(subprocess.run([sys.argv[1], '%.1f' % (s.end + 6), '/tmp/ev.txt', '/tmp/ev.f32'] + sys.argv[3:], capture_output=True, text=True).stderr.strip()); y = np.fromfile('/tmp/ev.f32', 'f4').reshape(-1, 2); n = len(y); y[-72000:] *= np.linspace(1, 0, 72000)[:, None] ** 2; sf.write(sys.argv[2], y, 48000, 'PCM_24')
