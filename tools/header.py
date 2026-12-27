"""python3 tools/header.py IN.npz OUT.h NAME : the measurements as numbers for the engine, every string brought to an even loudness"""
import sys, numpy as np, measure as X
z = np.load(sys.argv[1], allow_pickle=True); R = sorted(z['r'], key=lambda q: q['k']); SF, SL = z['SF'], z['SL']; SR = 44100
def loud(r): # what an ear makes of the first 0.7 s
    n = int(.7 * SR); t = np.arange(n) / SR; y = np.zeros((2, n))
    for f, l, a in zip(r['f'], r['loss'], r['A']): e = np.exp((-l + 2j * np.pi * f) * t); y += (a[:, None] * e).real
    F = np.fft.rfft(y, 2 ** 16); f = np.fft.rfftfreq(2 ** 16, 1 / SR); w = f ** 2 / (f ** 2 + 90 ** 2) * (1 + 1.0 * f ** 2 / (f ** 2 + 1700 ** 2)); return 10 * np.log10((np.abs(F * w) ** 2).sum() / 2 ** 16 / n * 2)
want = lambda k: np.interp(k, [24, 33, 45, 60, 72, 84, 93, 103], [1.0, 2.5, 1.5, 0, -1.0, -3.0, -5.5, -8.5])
M, S, B, T, E, soft = [], [], [], [], [], {}
for r in R:
    if r['has']: soft[r['k']] = r['colour']
def slope_of(k, f0): # dB a gentle finger loses, over frequency
    s = soft[min(soft, key=lambda q: abs(q - k))]; f0s = s[0, 0]; ok = ~np.isnan(s[:, 1]); xs = np.log(s[ok, 0] / f0s); ys = s[ok, 1]; ys = np.clip(ys - np.average(ys[:5]), -14, 6); trend = np.polyval(np.polyfit(xs, ys, 1), xs)
    ys = np.minimum(trend, 1) * .55 + ys * .45 - 1.7 * xs / np.log(2); ys = np.clip(ys, -26, 4); return lambda f: np.interp(np.log(np.maximum(f, 1) / f0), xs, ys)
for kind in ('hard', 'soft'):
    for r in R:
        q = r[kind]; k = r['k']
        if q is None: continue
        g = 10 ** ((want(k) - 18 - loud(q)) / 20); at = len(M); slope = slope_of(k, q['f0']); quiet = lambda f: 10 ** (-13 / 20 * np.clip((f - 1300) / 500, 0, 1)) if k < 34 else 1. # up there the two lowest recordings hold only hiss
        for f, l, a in zip(q['f'], q['loss'], q['A']):
            a = a * quiet(f); n = int(round(f / q['f0'])); n = n if n > 0 and abs(f / q['f0'] / n - 1) < .012 + .0006 * n else 0; M.append((f / q['f0'], l, *(g * v for v in (a[0].real, a[0].imag, a[1].real, a[1].imag)), slope(f), n))
        for f, a in zip(SF, q['S']): a = a * quiet(f); S.append((*(g * v for v in (a[0].real, a[0].imag, a[1].real, a[1].imag)), slope(f)))
        c = np.sqrt(X.NB[1:] * X.NB[:-1]); n = 20 * np.log10(np.maximum(q['N'] * g * np.array([quiet(f) for f in c])[:, None], 1e-7))
        for b in range(12): # a moment the tape could not show goes on falling as the ones before
            q = b / 11; n[b] -= [0, .5, 1.5, 4, 5, 5] # the last moments of the tapes are mostly hiss: wood and air fall at least this fast, the highs faster
            for i in range(1, 6): n[b, i] = max(-140, min(n[b, i], n[b, i - 1] - [0, -40 if b < 6 else -8, 0 if b > 7 else -30, 4 + 5 * q, 7 + 11 * q, 11 + 15 * q][i]))
        B.append(np.c_[n, slope(c)]); e = np.zeros(25)
        for v in M[at:]:
            if 0 < v[7] < 25: e[v[7]] += (v[2] ** 2 + v[3] ** 2 + v[4] ** 2 + v[5] ** 2) / (v[1] + 1.5)
        d = 10 * np.log10(e[1:] + 1e-12); E.append(np.maximum(d, d.max() - 60)); T.append((k, int(kind == 'soft'), at, len(M) - at))
fm = lambda v: ('%.4g' % v) + ('f' if '.' in '%.4g' % v or 'e' in '%.4g' % v else '.f')
row = lambda v, p='%.1ff': '{' + ','.join(p % x for x in v) + '},'
out = ['// Measured, not recorded: the resonances of a harp, made by tools/measure.py and tools/header.py. Nothing here is audio.', '// Source of the measurements: Versilian Community Sample Library (CC0). Included inside namespace eb.', f'namespace {sys.argv[3]} {{', 'inline constexpr int SHORTS = %d, TAKES = %d; inline double rise(double f) { return 380 + .35 * f; }' % (len(SF), len(T)),
       'inline constexpr float SF[] = {' + ','.join('%.1ff' % v for v in SF) + '};', 'inline constexpr float SL[] = {' + ','.join('%.1ff' % v for v in SL) + '};',
       'struct Mode { float ratio, loss, lr, li, rr, ri, soft; short n; };   // against the ground tone, 1/s, level and phase left and right, dB a gentle finger loses here, partial', 'struct Short { float lr, li, rr, ri, soft; };',
       'struct Take { short midi, gentle; int first, count; };              // one real pluck, taken apart', 'inline constexpr Mode MODE[] = {']
out += ['{%.6gf,%s,%d},' % (v[0] if v[0] % 1 else v[0] + 1e-6, ','.join(map(fm, v[1:7])), v[7]) for v in M] + ['};', 'inline constexpr Short SHORT[] = {'] + ['{' + ','.join(map(fm, v)) + '},' for v in S] + ['};', 'inline constexpr Take TAKE[] = {' + ','.join('{%d,%d,%d,%d}' % v for v in T) + '};', 'inline constexpr float PARTIAL[][24] = {   // dB, the colour of each take'] + [row(v) for v in E]
out += ['};', 'inline constexpr float BAND[] = {' + ','.join('%.1ff' % v for v in X.NB) + '};', 'inline constexpr float BREATH[][12][7] = {   // finger, wood, air: dB in twelve bands at six moments, and what a gentle finger loses'] + ['{' + ''.join(row(v) for v in b)[:-1] + '},' for b in B] + ['};', '}']
open(sys.argv[2], 'w').write('\n'.join(out) + '\n'); print(len(T), 'takes', len(M), 'resonances')
