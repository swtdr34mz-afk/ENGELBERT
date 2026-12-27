"""the draft: the picture with its words and lights. draft.py IN.exr OUT.png"""
import sys, os, math, numpy as np, OpenEXR, cv2; from PIL import Image, ImageDraw, ImageFont; from scipy import ndimage as nd
HERE = os.path.dirname(os.path.abspath(__file__)); c = OpenEXR.File(sys.argv[1]).channels(); raw = c['RGBA'].pixels.astype('f4'); z = raw[..., :3]; A3 = np.clip(raw[..., 3], 0, 1); W, H, k = 1500, 960, 3
if z.shape[1] != W: z = cv2.resize(z, (W, H), interpolation=cv2.INTER_CUBIC)
z = np.maximum(z, 0); YY, XX = np.mgrid[0:H, 0:W].astype('f4'); LIGHT = np.array([1., .70, .33]); HEAD = 47
yv = 1 - .30 * np.clip((np.hypot((XX - 800) / 1.25, YY - 430) - 420) / 520, 0, 1); 
F = {}
def font(n, s): return F.setdefault((n, s), ImageFont.truetype(f'{HERE}/fonts/Fraunces-{n}.ttf', int(s * k)))
def width(t, s, sp, n='Label'): f = font(n, s); return sum(f.getlength(q) / k + sp for q in t) - sp
class Ink: # a mask drawn three times too large
    def __init__(g): g.im = Image.new('L', (W * k, H * k), 0); g.d = ImageDraw.Draw(g.im)
    def text(g, x, y, t, s, sp=1.6, n='Label', a='m', v=255):
        w = width(t, s, sp, n); x = x - w / 2 if a == 'm' else x - w if a == 'r' else x; f = font(n, s)
        for q in t: g.d.text((x * k, y * k), q, fill=v, font=f, anchor='lm'); x += f.getlength(q) / k + sp
        return x
    def line(g, p, w, v=255): g.d.line([(a * k, b * k) for a, b in p], fill=v, width=int(w * k)); [g.d.ellipse([(a - w / 2) * k, (b - w / 2) * k, (a + w / 2) * k, (b + w / 2) * k], fill=v) for a, b in (p[0], p[-1])]
    def ring(g, x, y, r, w, a0=0, a1=360, v=255): n = max(3, int(abs(a1 - a0) / 1.5)); p = [(x + r * math.sin(math.radians(a)), y - r * math.cos(math.radians(a))) for a in np.linspace(a0, a1, n)]; g.line(p, w, v)
    def dot(g, x, y, r, v=255): g.d.ellipse([(x - r) * k, (y - r) * k, (x + r) * k, (y + r) * k], fill=v)
    def poly(g, p, v=255): g.d.polygon([(a * k, b * k) for a, b in p], fill=v)
    def out(g): return cv2.resize(np.asarray(g.im), (W, H), interpolation=cv2.INTER_AREA).astype('f4') / 255
gold, dim, lit, dark = Ink(), Ink(), Ink(), Ink()
# ---- the picture: the angel with her harp. Brought into the light of the panel, a little towards evening
aces = lambda z: np.clip((z * (2.51 * z + .03)) / (z * (2.43 * z + .59) + .14), 0, 1) ** (1 / 2.2); lut = np.r_[0, np.geomspace(1e-5, 12, 6000)]; back = lambda v: np.interp(v, aces(lut), lut)
SC, X0, Y0 = .932, 30, 84; M = np.float32([[SC, 0, -X0 * SC], [0, SC, Y0]]); warp = lambda a: cv2.warpAffine(a, M, (W, H), flags=cv2.INTER_AREA if SC < .5 else cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE); T = lambda x, y: ((x - X0) * SC, y * SC + Y0)
pic = np.clip(warp(cv2.imread(f'{HERE}/art/angel-clean.png').astype('f4')) / 255, 0, 1)[..., ::-1]; hand = np.clip(warp(cv2.imread(f'{HERE}/art/hand.png', 0).astype('f4')) / 255, 0, 1)
lm = pic.mean(-1, keepdims=True); pic = np.clip((lm + (pic - lm) * 1.10) * .93, 0, 1) ** 1.22; P3 = back(pic * .985); far = np.clip((np.hypot((XX - 770) / 1.15, YY - 470) - 330) / 520, 0, 1)[..., None]; P3 *= (1 - .58 * far ** 1.2) * np.array([1.03, 1., .95])
sh = cv2.GaussianBlur(nd.shift(A3, (9, 5), order=1), (0, 0), 9); P3 *= (1 - .62 * np.clip(sh, 0, 1))[..., None]
# ---- the strings: dead straight, from under the neck to the carved strip of the soundboard; her near hand lies before them
nk = np.array([[866.7, 383.3], [896.7, 388.7], [926.7, 386.7], [960, 376.7], [993.3, 353.3], [1016.7, 330], [1041.7, 301.7], [1063.3, 271.7], [1086.7, 231.7], [1110, 198.3], [1131.7, 175], [1150, 163.3], [1175, 156], [1192, 190]]); XS = [897 + (14.6 + (i - 1) * .285) * i for i in range(18)]; STR = []
for x in XS: y0 = np.interp(x, nk[:, 0], nk[:, 1]) - 15; y1 = 391 + (x - 863) * 1.4115 + 33; y1 = min(y1, 758 - (x - 1123) * 3.05) if x > 1112 else y1; a, b = T(x, y0); STR.append((a, b, T(x, y1)[1]))
ss = 4; keep = 1 - hand
for i, (x, y0, y1) in enumerate(STR):
    r = 1.05 + .65 * i / 17; m = Image.new('L', (17 * ss, H * ss), 0); ImageDraw.Draw(m).rectangle([(8.5 - r) * ss, y0 * ss, (8.5 + r) * ss, y1 * ss], fill=255); m = cv2.resize(np.asarray(m), (17, H), interpolation=cv2.INTER_AREA).astype('f4') / 255; xi = int(round(x)) - 8; sl = (slice(None), slice(xi, xi + 17)); u = np.arange(17) - 8.; m = m * keep[sl]
    s_ = np.exp(-((u - 2.8) / 1.5) ** 2)[None] * ((YY[:, :1] > y0 + 3) & (YY[:, :1] < y1)) * keep[sl]; P3[sl] *= (1 - .30 * s_)[..., None]
    y = YY[:, :1]; sheen = .62 + .30 * np.sin(y / 83. + i * .9) + .20 * np.sin(y / 31. + i * 2.1); prof = np.clip(1.0 - .60 * np.clip((u[None] + .3) / r, -1, 1.2), .25, 1.6); lit_ = np.clip(sheen + .22, .55, 1.45) * prof * np.clip((y - y0 + 4) / 26, .25, 1); col = np.array([1.05, .83, .56]) if i % 7 else np.array([.95, .40, .20]); P3[sl] = P3[sl] * (1 - m[..., None]) + m[..., None] * col * (lit_ * 1.15)[..., None]
peg = Ink(); eye_ = Ink()
for i, (x, y0, y1) in enumerate(STR): peg.dot(x, y0, 2.5); eye_.dot(x, y1, 2.3)
for g_, c_ in ((peg, (.95, .60, .24)), (eye_, (.95, .60, .24))): q = g_.out() * keep; sd = np.clip(nd.shift(q, (1.3, 1.0), order=1) - q, 0, 1); hl = np.clip(q - nd.shift(q, (1.2, 1.0), order=1), 0, 1); P3 = P3 * (1 - .7 * sd[..., None]) * (1 - q[..., None]) + q[..., None] * np.array(c_) * (.35 + 1.3 * hl)[..., None]
z = z + P3 * (1 - A3[..., None]) # (the render is already multiplied by its alpha)
# ---- head line
def toggle(x, t, on): (lit if on else dim).ring(x, HEAD, 7.2, 2.4); return gold.text(x + 17, HEAD + .5, t, 16, 1.5, a='l')
ic = 316, 354
for x in ic: gold.ring(x, HEAD, 12.5, 1.5)
gold.text(ic[0], HEAD, '?', 15); x, y = ic[1], HEAD; gold.poly([(x - 6.4, y - 3.4), (x + 3.6, y - 3.4), (x + 3.0, y + 3.6), (x + 1, y + 5), (x - 4, y + 5), (x - 5.8, y + 3.6)]); gold.ring(x + 3.8, y - .2, 2.7, 1.3, 0, 180); gold.line([(x - 7, y - 5.4), (x + 4.4, y - 5.4)], 1.3)
toggle(758, 'SCALE', True); toggle(868, 'WHITE KEYS', False); toggle(1042, 'MPE', True)
PX0, PX1 = 1140, 1462; dark.d.rounded_rectangle([PX0 * k, (HEAD - 20) * k, PX1 * k, (HEAD + 20) * k], 9 * k, fill=255); lit.poly([(PX0 + 17, HEAD), (PX0 + 28, HEAD - 6.5), (PX0 + 28, HEAD + 6.5)]); lit.text((PX0 + PX1) / 2 - 28, HEAD + .5, 'INIT', 20, 2.2); lit.poly([(PX1 - 75, HEAD), (PX1 - 86, HEAD - 6.5), (PX1 - 86, HEAD + 6.5)]); lit.text(PX1 - 14, HEAD + .5, 'SAVE', 15, 1.2, a='r')
# ---- the tablet: scale and pedals, which harp, which octave, the touch of the hand and of the tape
def acc(ink, x, y, kind, s=1.): # flat, natural, sharp, drawn: they must be as bold as the letters
    if kind < 0: ink.line([(x - 2.6 * s, y - 9 * s), (x - 2.6 * s, y + 5.4 * s)], 1.7 * s); ink.ring(x - 1.0 * s, y + 1.8 * s, 3.5 * s, 1.9 * s, -25, 200)
    elif kind > 0: [ink.line([(x + q * s, y - 7 * s), (x + q * s, y + 7 * s)], 1.5 * s) for q in (-2.1, 2.1)]; [ink.line([(x - 4.6 * s, y + q * s + 1.3 * s), (x + 4.6 * s, y + q * s - 1.3 * s)], 2.1 * s) for q in (-2.4, 2.8)]
    else: ink.line([(x - 2.4 * s, y - 8 * s), (x - 2.4 * s, y + 3.6 * s)], 1.5 * s); ink.line([(x + 2.4 * s, y - 3.6 * s), (x + 2.4 * s, y + 8 * s)], 1.5 * s); [ink.line([(x - 2.4 * s, y + q * s + .8 * s), (x + 2.4 * s, y + q * s - .8 * s)], 2.0 * s) for q in (-3, 3)]
mx = 1374; w1, w2 = width('E', 20, 1.6), width('MAJOR', 20, 1.6); x = mx - (w1 + 26 + w2) / 2; lit.text(x, 449, 'E', 20, 1.6, a='l'); acc(lit, x + w1 + 10, 449, -1, 1.1); lit.text(x + w1 + 26, 449, 'MAJOR', 20, 1.6, a='l')
for row, y in (((('D', 0), ('C', 0), ('B', -1)), 487), ((('E', -1), ('F', 0), ('G', 0), ('A', -1)), 516)):
    for i, (n, st) in enumerate(row): x = mx + (i - (len(row) - 1) / 2) * 46 - 9; gold.text(x, y, n, 17); acc(lit if st else dim, x + 18, y, st, .92)
def block(y, name, rows, on):
    w = width(name, 14.5, 1.8); gold.text(mx, y, name, 14.5, 1.8); [gold.line([(mx + q * (w / 2 + 12), y), (mx + q * 92, y)], 1.1, 120) for q in (-1, 1)]
    for r_, o_ in enumerate(rows):
        ws = [width(o, 14, 1.) for o in o_]; g = 26; x = mx - (sum(ws) + g * (len(o_) - 1)) / 2
        for o, q in zip(o_, ws): (lit if o == on else dim).text(x, y + 25 + 23 * r_, o, 14, 1., a='l'); x += q + g
block(560, 'HARP', (('CONCERT', 'CELTIC'),), 'CONCERT'); block(627, 'OCTAVE', (('0', '-1', '-2'),), '0'); block(694, 'SAG', (('OFF', 'LIGHT'), ('MEDIUM', 'HEAVY')), 'LIGHT'); block(785, 'TAPE', (('OFF', 'LIGHT'), ('WARM', 'DARK')), 'OFF')
# ---- knobs
NAMES = 'FINGER WARM WOOD RING HALO LIFE TOUCH WIDTH STAGE ROOM SIZE VOLUME'.split(); VAL = (.50, .42, .55, .85, .45, .50, .50, .62, .40, .30, .45, .72)
for i, (n, v) in enumerate(zip(NAMES, VAL)):
    x, KY = 80 + 122 * (i % 3), 521 + 122 * (i // 3); gold.text(x, KY - 60, n, 15, 1.4); dim.ring(x, KY, 42.6, 1.8, -135, 135, 70); lit.ring(x, KY, 42.6, 3.7, -135, -135 + 270 * v); a = math.radians(-135 + 270 * v); s_, c_ = math.sin(a), math.cos(a); dark.line([(x + 7 * s_, KY - 1 - 7 * c_), (x + 18.5 * s_, KY - 1 - 18.5 * c_)], 4.2)
G, D, L, K = gold.out(), dim.out(), lit.out(), dark.out()
# ---- leaf gold letters on the painted wood: they take the light of the place, are worn, and carry a thin edge
rg = np.random.default_rng(4); wear = nd.gaussian_filter(rg.normal(size=(H, W)), 1.1); wear /= wear.std(); w2 = nd.gaussian_filter(rg.normal(size=(H, W)), 5); w2 /= w2.std(); worn = np.clip(1.25 - .55 * np.clip(wear * .6 + w2 * .7 - .75, 0, 2), .25, 1)
def leaf(z, m, col, gain): e = np.clip(m - nd.shift(m, (1.1, .9), order=1), 0, 1); s = np.clip(nd.gaussian_filter(nd.shift(m, (1.6, 1.2), order=1), .9) - m, 0, 1); q = m * worn; return (z * (1 - .75 * s[..., None])) * (1 - q[..., None]) + q[..., None] * np.array(col) * (gain * (1 + .10 * w2) * yv + .9 * e)[..., None]
glass = cv2.GaussianBlur(z, (0, 0), 7) * .05 + np.array([.003, .004, .008]); p = K[..., None]; top = (YY < 200)[..., None]; edge = np.clip(nd.maximum_filter(K, 5) - K, 0, 1)[..., None] * top; z = np.where(top, z * (1 - p) + glass * p, z); z = z * (1 - edge) + edge * np.array([.55, .34, .11]) * np.clip(1.15 - (YY[..., None] - HEAD) / 40, .4, 2)
z = np.where(top, z, z * (1 - p) + p * np.array([.42, .20, .045]) * (.55 + .6 * nd.shift(K, (1.4, 1.1), order=1)[..., None])) # the pointer: gold laid into a groove
z = leaf(z, D * .95, (.52, .36, .19), .62); z = leaf(z, G, (.88, .56, .21), .82)
n = Ink(); n.text(563, HEAD + 1, 'ENGELBERT', 45, 3.2, n='Name'); m = n.out(); bl = cv2.GaussianBlur(m, (0, 0), 1.6); nx, ny = -np.gradient(bl, axis=1), -np.gradient(bl, axis=0); rel = np.clip(.62 + 2.6 * (-(nx) * .6 - ny * .8), .12, 2.4); sh = np.clip(cv2.GaussianBlur(nd.shift(m, (3.4, 2.6), order=1), (0, 0), 1.8) - m, 0, 1); z = z * (1 - .85 * sh[..., None]); q = m * np.clip(worn + .12, 0, 1); z = z * (1 - q[..., None]) + q[..., None] * np.array([1., .62, .21]) * (rel * .98)[..., None] + (m - q)[..., None] * np.array([.16, .035, .015])
tag = Image.open(f'{HERE}/../../res/swtdr34mz-tag.png' if os.path.exists(f'{HERE}/../../res/swtdr34mz-tag.png') else '/home/claude/art/swtdr34mz-tag.png').convert('RGBA'); tw = 236; tag = tag.resize((tw, round(tag.height * tw / tag.width)), Image.LANCZOS); t = np.zeros((H, W), 'f4'); y0 = HEAD - tag.height // 2; t[y0:y0 + tag.height, 40:40 + tw] = np.asarray(tag)[..., 3] / 255.; z = leaf(z, t, (.88, .56, .21), .82)
# ---- strings that sound: a spindle of light, brightest where they swing widest
S = np.zeros((H, W), 'f4')
for i, amp in ((2, .6), (5, .75), (8, .9), (10, .75)):
    x, y0, y1 = STR[i]; u = np.clip((YY - y0) / (y1 - y0), 0, 1); a = (2.0 + 2.6 * i / 17) * amp * np.sin(np.pi * u); d = np.abs(XX - x); on = (YY > y0) & (YY < y1); body = np.exp(-((d - a) / .8) ** 2) * .8 + np.exp(-(d / 1.1) ** 2) * .55 + (d < a) * .22; S += np.where(on, body * amp * np.clip(np.sin(np.pi * u) * 1.3, .15, 1), 0)
S *= keep
# ---- light: a white-hot middle, a warm glow that falls on everything around
hal = np.zeros((H, W), 'f4')
src = L[..., None] * LIGHT * 1.0 + S[..., None] * LIGHT * .75
for r_, g_ in ((3, .50), (9, .34), (26, .17), (70, .06)): z = z + cv2.GaussianBlur(src, (0, 0), r_) * g_ * (1 + 5 * z / (z + .15) * (r_ > 8) * .6)
for r_, g_ in ((10, .16), (34, .12), (90, .10)): z = z + cv2.GaussianBlur(hal[..., None] * LIGHT * 4, (0, 0), r_) * g_
z = z * (1 - L[..., None] * .9) + L[..., None] * np.array([1.9, 1.42, .82]) * 1.15 + np.minimum(S, 1.6)[..., None] * np.array([1.5, 1.05, .52]) * .8
aces = lambda z: np.clip((z * (2.51 * z + .03)) / (z * (2.43 * z + .59) + .14), 0, 1) ** (1 / 2.2); o = aces(np.maximum(z, 0)); o = np.clip(o + rg.normal(size=(H, W, 1)) * .004, 0, 1); Image.fromarray((o * 255 + .5).astype('u1')).save(sys.argv[2])
