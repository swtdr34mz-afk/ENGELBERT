"""every string alone, firm and gentle: loudness, colour, length, and whether the start clicks"""
import os, subprocess, sys, numpy as np      # HARP=1: the celtic one
K = list(range(24, 104)); 
def play(v, take): open('/tmp/e.txt', 'w').write(''.join('%.4f 1 %d %g\n%.4f 3 0 1\n' % (i * 2 + .1, k, v, i * 2 + 1.9) for i, k in enumerate(K))); subprocess.run([sys.argv[1], str(len(K) * 2), '/tmp/e.txt', '/tmp/o.f32', 'raw=1', 'human=0', 'halo=0', 'harp=' + os.environ.get('HARP', '0'), 'take=%d' % take], capture_output=True); return np.fromfile('/tmp/o.f32', 'f4').reshape(-1, 2).T
f = np.fft.rfftfreq(65536, 1 / 48000); W = f ** 2 / (f ** 2 + 90 ** 2) * (1 + f ** 2 / (f ** 2 + 1700 ** 2)); R = {}
take = int(sys.argv[3]) if len(sys.argv) > 3 else 0
for v in (1, .5, .2):
    y = play(v, take)
    for i, k in enumerate(K):
        a = y[:, int((i * 2 + .1) * 48000):][:, :33600]; F = (np.abs(np.fft.rfft(a, 65536)) * W) ** 2; P = F.sum(0); L = 10 * np.log10(P.sum() / 65536 / 33600 * 2 + 1e-15); C = np.exp((P * np.log(f + 1)).sum() / P.sum()); e = 10 * np.log10((a[:, 24000:] ** 2).mean() / (a[:, 2400:7200] ** 2).mean() + 1e-12); z = y[:, int((i * 2 + .1) * 48000) - 20:][:, :4020]; j = np.abs(np.diff(z[:, :120], 2)).max() / np.abs(np.diff(z[:, 120:], 2)).max(); R[k, v] = (L, C, e, j, np.abs(a).max())
print('key  loud f/m/p        colour Hz f/m/p     fall dB  start  peak')
for k in K: a, b, c = R[k, 1], R[k, .5], R[k, .2]; print(k, '%6.1f %6.1f %6.1f  %6.0f %6.0f %6.0f  %6.1f %5.1f %5.2f' % (a[0], b[0], c[0], a[1], b[1], c[1], a[2], a[3], a[4]))
if len(sys.argv) > 2: # writes the trim: loudness on one smooth line, for the firm plucks (3rd argument 0) and the gentle ones (1)
    T = np.array(eval('[' + open(sys.argv[2]).read().replace('f', '').replace('{', '[').replace('}', ']') + ']')); want = np.interp(K, [24, 33, 45, 60, 72, 84, 93, 103], [-16, -15.2, -16.2, -17.8, -19.6, -22, -24.5, -28]); d = T[take]
    for i, k in enumerate(K): d[i + 1] += np.clip(want[i] - (R[k, 1][0] * .5 + (R[k, .5][0] + 7.6) * .5), -7, 7)
    d[0] = d[1]; d[-1] = d[-2]; open(sys.argv[2], 'w').write(',\n'.join('{' + ','.join('%.2ff' % v for v in t) + '}' for t in T) + '\n')
