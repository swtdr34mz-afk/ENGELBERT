"""takes a plucked string apart: every resonance with its frequency, loss, level and phase left and right, then the first moment as many short ones.
python3 tools/measure.py harp|folk OUT.npz   (recordings: VCSL, CC0, github.com/sgossner/VCSL, folder in VCSL=...)"""
import glob, os, re, sys, numpy as np, soundfile as sf
from scipy.signal import firwin, fftconvolve
from multiprocessing import Pool
os.environ.setdefault('OMP_NUM_THREADS', '1')
SR = 44100; N = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)
ROOT = os.environ.get('VCSL', '/home/claude/ref/VCSL') + '/Chordophones/Composite Chordophones/'
def files(which):
    out = {}
    for f in glob.glob(ROOT + ('Concert Harp' if which == 'harp' else 'Folk Harp') + '/*.wav'):
        m = re.search(r'_([A-G])(#?)(\d)_(\w+)\.wav', f); k = 12 * (int(m[3]) + (1 if which == 'harp' else 2)) + N[m[1]] + (m[2] == '#')
        out.setdefault(k, {})['hard' if m[4][0] == 'f' or 'v3' in m[4] else 'soft'] = f
    return out
def load(f):
    x, sr = sf.read(f); assert sr == SR; a = np.abs(x).max(1); h = 32; e = np.array([a[i:i + h].max() for i in range(0, min(len(a) - h, SR // 5), h)]); on = np.argmax(e > .06 * a.max()) * h
    on = max(0, on - int(.0015 * SR)); y = x[on:].T.copy(); y[:, :44] *= np.sin(np.linspace(0, np.pi / 2, 44)) ** 2; return y - y.mean(1, keepdims=True)
def ground(y, k): # the true pitch
    s = y.sum(0)[int(.06 * SR):int(1.6 * SR)]; n = 2 ** 20; F = np.abs(np.fft.rfft(s * np.hanning(len(s)), n)); g = 440 * 2 ** ((k - 69) / 12); c = g * 2 ** (np.linspace(-60, 60, 241) / 1200)
    return c[np.argmax(sum(np.log(1e-5 * F.max() + F[np.minimum((c * p * n / SR).astype(int), len(F) - 1)]) for p in range(1, 6 if k < 80 else 3)))]
def poles(y, f0, top=12500):
    div = max(1, int(np.ceil(f0 / 190))); bw = f0 / div; got = []; edges = np.arange(1 if div == 1 else max(1, int(np.ceil(55 / bw))), int(top / bw) + 1)
    for b in edges:
        fc = b * bw; D = max(1, int(SR / (2.2 * bw))); taps = int(3.2 * D) * 2 + 1; h = firwin(taps, bw * .62, fs=SR); rs = SR / D
        T = min(y.shape[1], int(SR * min(7, 1.2 + 900 / fc * 1.5))); t = np.arange(T); z = [fftconvolve(c[:T] * np.exp(-2j * np.pi * fc * t / SR), h, 'same')[int(.012 * SR) + taps // 2::D] for c in y]
        z = np.array(z); e = (np.abs(z) ** 2).sum(0); floor = np.median(e[-max(4, len(e) // 8):]); end = len(e) - np.argmax(e[::-1] > max(floor * 4, e.max() * 1e-6)); end = int(np.clip(end, 24, 520)); z = z[:, :end]
        n = z.shape[1]
        if n < 16: continue
        L = n // 2; H = np.hstack([np.lib.stride_tricks.sliding_window_view(c, L).T for c in z]); U, S, _ = np.linalg.svd(H, full_matrices=False)
        noise = np.median(S[len(S) // 2:]) if len(S) > 12 else 0; r = int(min(7 if div == 1 else 6, (S > max(S[0] * .004, noise * 3)).sum()));
        if r == 0: continue
        P = np.linalg.eigvals(np.linalg.lstsq(U[:-1, :r], U[1:, :r], rcond=None)[0]); 
        for p in P:
            f = fc + np.angle(p) * rs / 2 / np.pi; l = -np.log(max(1e-9, abs(p))) * rs
            if abs(f - fc) <= bw * .5 and .12 < l < 90: got.append((f, l))
    got.sort(); out = []
    for f, l in got: # two that nobody can tell apart are one
        if out and abs(f - out[-1][0]) < .03 and abs(l - out[-1][1]) < .3: continue
        out.append((f, l))
    return np.array(out)
def gram(p, w0, n): # sums of products of damped cosines and sines, worked out, not added up
    z = np.exp(p); 
    def s(q): q0 = q ** w0 if w0 else 1; return q0 * (1 - q ** n) / (1 - q)
    A = s(z[:, None] * z[None]); B = s(z[:, None] * z.conj()[None]); return np.block([[.5 * (A + B).real, -.5 * (A - B).imag], [-.5 * (A + B).imag, .5 * (B - A).real]])
def rhs(p, y, w0, n):
    t = np.arange(w0, w0 + n); r = np.empty((2 * len(p), len(y)))
    for i in range(len(p)): e = np.exp(p[i] * t); r[i] = y[:, w0:w0 + n] @ e.real; r[i + len(p)] = -(y[:, w0:w0 + n] @ e.imag)
    return r
def solve(p, y, w0, n, ridge): G = gram(p, w0, n); d = np.diag(G).copy(); a = np.linalg.solve(G + np.diag(d * ridge + 1e-12), rhs(p, y, w0, n)); m = len(p); return a[:m] + 1j * a[m:]
def sound(p, a, n): 
    t = np.arange(n); y = np.zeros((a.shape[1], n))
    for i in range(len(p)): e = np.exp(p[i] * t); y += (a[i][:, None] * e[None]).real
    return y
RISE = lambda f: 380 + .35 * f # 1/s
def comp(p): return p - RISE(np.abs(p.imag) * SR / 2 / np.pi) / SR
RAMP = lambda m: np.sin(np.minimum(1, np.arange(m) / (.0014 * SR)) * np.pi / 2) ** 2 # the first moment opens softly, whatever is made of it
SF = np.geomspace(70, 14500, 220); SL = 45 + .055 * SF + 25; SP = (-SL + 2j * np.pi * SF) / SR
KEEP = 168
def whiten(y, order=36): # a filter that makes every region of this sound equally important
    F = (np.abs(np.fft.rfft(y, 16384)) ** 2).sum(0); F = np.maximum(F, F.max() * 1e-9); c = np.fft.irfft(F)[:order + 1]; c[0] *= 1 + 1e-9; from scipy.linalg import solve_toeplitz; return np.r_[1, -solve_toeplitz(c[:-1], c[1:])]
def first(r, y): # the first moment. All regions count the same, the highs too: a jump at the start would be a click, and is seen here
    from scipy.signal import lfilter
    m = r.shape[1]; t = np.arange(m); E = np.exp(SP[None] * t[:, None]); E *= RAMP(m)[:, None]; X = np.hstack([E.real, -E.imag]); w = whiten(y); A = lfilter(w, 1, X, axis=0); B = lfilter(w, 1, r.T, axis=0); u = .25 * np.sqrt((B ** 2).mean() / (r ** 2).mean()); A = np.vstack([A, X * u]); B = np.vstack([B, r.T * u])
    G = A.T @ A; a = np.linalg.solve(G + np.diag(np.diag(G) * 1.5e-2 + 1e-12), A.T @ B); q = len(SP); return a[:q] + 1j * a[q:]
NB = np.geomspace(150, 13000, 13); NT = [0, .008, .025, .07, .18, .45, 1.1] # what is no resonance: finger, wood, air. Twelve bands, six moments
def breath(r, tail): # its strength, without the hiss of the recording
    from scipy.signal import butter, sosfiltfilt
    out = np.zeros((12, 6))
    for b in range(12):
        sos = butter(2, NB[b:b + 2], 'bp', fs=SR, output='sos'); x = sosfiltfilt(sos, np.pad(r, ((0, 0), (400, 0))))[:, 400:]; z = sosfiltfilt(sos, tail); hiss = (z ** 2).mean()
        for i in range(6):
            u, v = int(NT[i] * SR), int(NT[i + 1] * SR); e = (x[:, u:v] ** 2).mean() if x.shape[1] >= v else 0; out[b, i] = np.sqrt(max(0, e - 1.2 * hiss))
    return out
def layer(h, k): # one pluck, taken apart
    f0 = ground(h, k); P = poles(h, f0); P = P[P[:, 1] > .12 + np.maximum(0, P[:, 0] - 250) / 1100]; n = min(h.shape[1], int(5 * SR)); w = int(.014 * SR); m = int(.11 * SR)
    for left in (min(len(P), 420), KEEP): # the ones that matter to an ear stay, the others go, and what stays is weighed again
        p = (-P[:, 1] + 2j * np.pi * P[:, 0]) / SR; A = solve(p, h, w, n - w, 2e-4); e = (np.abs(A) ** 2).sum(1) * np.exp(-2 * P[:, 1] * .014) / (P[:, 1] + 2) * np.clip(P[:, 0] / 300, .25, 8) ** 1.3; o = np.sort(np.argsort(-e)[:left]); P = P[o]
    p = (-P[:, 1] + 2j * np.pi * P[:, 0]) / SR; A = solve(p, h, w, n - w, 2e-4); r = h[:, :m] - sound(p, A, m) + sound(comp(p), A, m); S = first(r, h[:, :m])
    g = min(h.shape[1], int(1.15 * SR)); rest = h[:, :g] - sound(p, A, g) + sound(comp(p), A, g); q = int(.3 * SR); rest[:, :min(g, q)] -= (sound(SP, S, q) * RAMP(q))[:, :g]; b = lambda u, v: 10 * np.log10((u ** 2).sum() / (v ** 2).sum())
    return dict(f0=f0, f=P[:, 0], loss=P[:, 1], A=A, S=S, N=breath(rest, h[:, -int(.35 * SR):]), left=(b(rest[:, :m], h[:, :m]), b(rest[:, m:], h[:, m:g])))
def one(a):
    k, fs = a; h = load(fs['hard']); r = dict(k=k, hard=layer(h, k)); f0 = r['hard']['f0']
    # a softer hand: how much each region loses, third of an octave by third (or partial by partial where they lie wider)
    y = load(fs.get('soft', fs['hard'])); q = int(.75 * SR); edges = [f0 * (i - .5) for i in range(1, 9)]
    while edges[-1] < 15000: edges.append(edges[-1] * 1.19)
    spec = lambda x: (np.abs(np.fft.rfft(x[:, :q], 2 ** 16)) ** 2).sum(0); fr = np.fft.rfftfreq(2 ** 16, 1 / SR); H, Y = spec(h), spec(y); bg = lambda x: (np.abs(np.fft.rfft(x[:, -q // 2:], 2 ** 16)) ** 2).sum(0) * 2; nh, ny = bg(h), bg(y); g = []
    for u, v in zip(edges[:-1], edges[1:]):
        i = (fr >= u) & (fr < v); eh, ey = H[i].sum(), Y[i].sum(); ok = ey > 3 * ny[i].sum() and eh > 3 * nh[i].sum(); g.append((np.sqrt(u * v), 10 * np.log10(ey / eh) if ok else np.nan))
    r['colour'] = np.array(g); r['has'] = 'soft' in fs; quiet = 10 * np.log10((y[:, -int(.35 * SR):] ** 2).mean() / (y[:, :q] ** 2).mean()); r['soft'] = layer(y, k) if r['has'] and quiet < -34 else None # a second real pluck, where the tape is quiet enough
    print(k, f'{f0:.2f} Hz', *(f"{n}: {len(r[n]['f'])} left start %.1f tone %.1f" % r[n]['left'] if r[n] else 'no second pluck (%.0f dB)' % quiet for n in ('hard', 'soft')), flush=True); return r
if __name__ == '__main__':
    F = files(sys.argv[1])
    with Pool(2) as q: R = q.map(one, sorted(F.items()), 1)
    np.savez(sys.argv[2], r=np.array(R, dtype=object), SF=SF, SL=SL)
