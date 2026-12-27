"""what separates a calculated pluck from a real one: what lies between the partials (finger, wood, air), how the highs start, how the pitch settles. dB against the partials"""
import sys, subprocess, numpy as np; sys.path.insert(0, 'tools'); import measure as M
from scipy.signal import stft
F = M.files('harp'); K = [38, 45, 48, 52, 55, 59, 62, 65, 69, 72, 76, 79, 83]
def play(v, *o): open('/tmp/e.txt', 'w').write(''.join('%.4f 1 %d %g\n%.4f 3 0 1\n' % (i * 3 + .1, k, v, i * 3 + 2.9) for i, k in enumerate(K))); subprocess.run([sys.argv[1], str(len(K) * 3), '/tmp/e.txt', '/tmp/o.f32', 'raw=1', 'sr=44100', *o], capture_output=True); y = np.fromfile('/tmp/o.f32', 'f4').reshape(-1, 2).T; return [y[:, int((i * 3 + .1) * 44100):][:, :int(2.7 * 44100)] for i in range(len(K))]
T = [(0, .02), (.02, .06), (.06, .15), (.15, .4), (.4, 1)]
def between(x, k): # share of the sound off the partials, 150 Hz .. 8 kHz, in five moments
    f0 = 440 * 2 ** ((k - 69) / 12); n = int(max(4 / f0, .035) * 44100) // 2 * 2; f, t, Z = stft(x.sum(0), 44100, nperseg=n, noverlap=n - 64, boundary=None, window='blackmanharris' if False else 'hann', nfft=8192); P = np.abs(Z) ** 2; h = f / f0; off = (np.abs(h - np.round(h)) > .36) & (f > 150) & (f < 8000); on = ~off & (f > 150) & (f < 8000); t = t - n / 2 / 44100
    return [10 * np.log10(P[off][:, (t >= a) & (t < b)].mean() / P[on][:, (t >= a) & (t < b)].mean()) for a, b in T]
def bright(x): # above 2 kHz against below, in five moments
    f, t, Z = stft(x.sum(0), 44100, nperseg=512, noverlap=448, boundary=None); P = np.abs(Z) ** 2; return [10 * np.log10(P[f > 2000][:, (t >= a) & (t < b)].sum() / P[f < 2000][:, (t >= a) & (t < b)].sum()) for a, b in [(0, .012)] + T[1:]]
def glide(x, k): # cents of the strongest low partials, early against late
    f0 = 440 * 2 ** ((k - 69) / 12); y = x.sum(0); out = []
    for p in (1, 2, 3):
        c = y * np.exp(-2j * np.pi * f0 * p * np.arange(len(y)) / 44100); w = np.hanning(int(5 / f0 * 44100)); c = np.convolve(c, w / w.sum(), 'same'); ph = np.unwrap(np.angle(c)); fr = lambda a, b: np.polyfit(np.arange(int(a * 44100), int(b * 44100)), ph[int(a * 44100):int(b * 44100)], 1)[0] * 44100 / 2 / np.pi
        out.append(1200 * np.log2((f0 * p + fr(.03, .09)) / (f0 * p + fr(.6, 1.1))))
    return out
if __name__ == '__main__':
    E = play(1, 'human=0', 'halo=0'); H = play(.55, 'human=0', 'halo=0'); fm = lambda v: ' '.join('%5.0f' % q for q in v); A = []
    print('key        between partials                bright start               glide 1 2 3')
    for i, k in enumerate(K):
        r, s = M.load(F[k]['hard']), M.load(F[k]['soft'])
        for n, x in (('real f', r), ('ours f', E[i]), ('real mf', s), ('ours .55', H[i])): q = between(x, k) + bright(x) + glide(x, k); A.append(q); print(k, n.ljust(9), fm(q[:5]), '|', fm(q[5:10]), '|', fm(q[10:]))
    A = np.array(A).reshape(len(K), 4, -1); print('mean difference ours - real, firm:', fm(np.median(A[:, 1] - A[:, 0], 0)), '\n                           middle:', fm(np.median(A[:, 3] - A[:, 2], 0)))
