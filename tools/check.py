"""every measured string played by the engine next to its recording: level over time and colour, in dB"""
import sys, subprocess, numpy as np; sys.path.insert(0, 'tools'); import measure as M
F = M.files('harp'); K = sorted(F); open('/tmp/e.txt', 'w').write(''.join('%.4f 1 %d 1\n%.4f 3 0 1\n' % (i * 4 + .1, k, i * 4 + 3.9) for i, k in enumerate(K)))
print(subprocess.run(['/tmp/render', str(len(K) * 4), '/tmp/e.txt', '/tmp/o.f32', 'raw=1', 'human=0', 'halo=0', 'sr=44100'], capture_output=True, text=True).stderr); y = np.fromfile('/tmp/o.f32', 'f4').reshape(-1, 2).T
B = [40, 120, 300, 700, 1500, 3000, 6000, 12000]; T = [(0, .012), (.012, .05), (.05, .2), (.2, .6), (.6, 1.5), (1.5, 3)]
for i, k in enumerate(K):
    r = M.load(F[k]['hard']); a = y[:, int((i * 4 + .1) * 44100):][:, :int(3.7 * 44100)]; sp = lambda x: [10 * np.log10((np.abs(np.fft.rfft(x[:, :26000], 65536)) ** 2)[:, (f >= u) & (f < v)].sum() + 1e-9) for u, v in zip(B, B[1:])]; f = np.fft.rfftfreq(65536, 1 / 44100); lv = lambda x: [10 * np.log10((x[:, int(u * 44100):int(v * 44100)] ** 2).mean() + 1e-12) if x.shape[1] > v * 44100 else np.nan for u, v in T]
    d = np.array(sp(a)) - sp(r); e = np.array(lv(a)) - lv(r); m = np.nanmean(e[:4]); print(k, 'bands', ' '.join('%5.1f' % v for v in d - m), '| time', ' '.join('%5.1f' % v for v in e - m))
