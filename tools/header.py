"""python3 tools/header.py IN.npz OUT.h NAME : the measurements as numbers for the engine, every string brought to an even loudness"""
import sys, numpy as np
z = np.load(sys.argv[1], allow_pickle=True); R = sorted(z['r'], key=lambda q: q['k']); SF, SL = z['SF'], z['SL']; SR = 44100
def loud(r): # what an ear makes of the first 0.7 s of a firm stroke
    n = int(.7 * SR); t = np.arange(n) / SR; y = np.zeros((2, n))
    for f, l, a in zip(r['f'], r['loss'], r['A']): e = np.exp((-l + 2j * np.pi * f) * t); y += (a[:, None] * e).real
    F = np.fft.rfft(y, 2 ** 16); f = np.fft.rfftfreq(2 ** 16, 1 / SR); w = f ** 2 / (f ** 2 + 90 ** 2) * (1 + 1.0 * f ** 2 / (f ** 2 + 1700 ** 2)); return 10 * np.log10((np.abs(F * w) ** 2).sum() / 2 ** 16 / n * 2)
# firm strokes should be this loud, against middle C: the wire strings carry, the top stays gentle
want = lambda k: np.interp(k, [24, 33, 45, 60, 72, 84, 93, 103], [1.0, 2.5, 1.5, 0, -1.0, -3.0, -5.5, -8.5])
out = ['// Measured, not recorded: the resonances of a harp, made by tools/measure.py and tools/header.py. Nothing here is audio.', '// Source of the measurements: Versilian Community Sample Library (CC0). Included inside namespace eb.', f'namespace {sys.argv[3]} {{', 'inline constexpr int SHORTS = %d; inline double rise(double f) { return 380 + .35 * f; }' % len(SF),
       'inline constexpr float SF[] = {' + ','.join('%.1ff' % v for v in SF) + '};', 'inline constexpr float SL[] = {' + ','.join('%.1ff' % v for v in SL) + '};']
M, S, K, E = [], [], [], []; soft = {}
for r in R:
    if r['has']: soft[r['k']] = r['soft']
for r in R:
    k = r['k']; g = 10 ** ((want(k) - 18 - loud(r)) / 20); at = len(M); s = soft[min(soft, key=lambda q: abs(q - k))]; f0s = s[0, 0]; ok = ~np.isnan(s[:, 1]); xs = np.log(s[ok, 0] / f0s); ys = s[ok, 1]
    ys = np.clip(ys - np.average(ys[:5]), -14, 6); trend = np.polyval(np.polyfit(xs, ys, 1), xs); ys = np.minimum(trend, 1) * .55 + ys * .45 - 1.7 * xs / np.log(2); ys = np.clip(ys, -26, 4); slope = lambda f: np.interp(np.log(np.maximum(f, 1) / r['f0']), xs, ys)
    quiet = lambda f: 10 ** (-13 / 20 * np.clip((f - 1300) / 500, 0, 1)) if k < 34 else 1. # up there the two lowest recordings hold only hiss
    for f, l, a in zip(r['f'], r['loss'], r['A']):
        a = a * quiet(f); n = int(round(f / r['f0'])); n = n if n > 0 and abs(f / r['f0'] / n - 1) < .012 + .0006 * n else 0; M.append((f / r['f0'], l, *(g * v for v in (a[0].real, a[0].imag, a[1].real, a[1].imag)), slope(f), n))
    for f, a in zip(SF, r['S']): a = a * quiet(f); S.append((*(g * v for v in (a[0].real, a[0].imag, a[1].real, a[1].imag)), slope(f)))
    e = np.zeros(25)
    for v in M[at:]:
        if 0 < v[7] < 25: e[v[7]] += (v[2] ** 2 + v[3] ** 2 + v[4] ** 2 + v[5] ** 2) / (v[1] + 1.5)
    n = np.arange(1, 25); d = 10 * np.log10(e[1:] + 1e-12); E.append(np.maximum(d, d.max() - 60))
    K.append((k, at, len(M) - at, 1200 * np.log2(r['f0'] / (440 * 2 ** ((k - 69) / 12)))))
    print(k, 'gain %.1f dB' % (20 * np.log10(g)))
fm = lambda v: ('%.4g' % v) + ('f' if '.' in '%.4g' % v or 'e' in '%.4g' % v else '.f')
out += ['struct Mode { float ratio, loss, lr, li, rr, ri, soft; short n; };   // against the ground tone, 1/s, level and phase left and right, dB a gentle finger loses here, partial', 'struct Short { float lr, li, rr, ri, soft; };', 'struct Key { short midi; int first, count; float cents; };', 'inline constexpr Mode MODE[] = {']
out += ['{%.6gf,%s,%d},' % (v[0] if v[0] % 1 else v[0] + 1e-6, ','.join(map(fm, v[1:7])), v[7]) for v in M] + ['};', 'inline constexpr Short SHORT[] = {'] + ['{' + ','.join(map(fm, v)) + '},' for v in S] + ['};', 'inline constexpr Key KEY[] = {' + ','.join('{%d,%d,%d,%.2ff}' % v for v in K) + '};', 'inline constexpr float PARTIAL[][24] = {   // dB, the colour of each string'] + ['{' + ','.join('%.1ff' % x for x in v) + '},' for v in E] + ['};', '}']
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')
