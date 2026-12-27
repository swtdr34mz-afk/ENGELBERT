"""the plugin's pictures: compose.py PANEL.exr ../../res/gui     (PANEL.exr = panel.py at 200 %)
panel.jpg at rest with everything that never changes, lit.jpg the same with every word, switch and ring alight; hand.png = what lies before the strings; src/Keys.h = where things are.
What moves (strings that sound, pointers, the display, the pedals) is drawn by the plugin."""
import sys, os, math, numpy as np, OpenEXR, cv2; from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = sys.argv[2]; os.makedirs(OUT, exist_ok=True); K = 2; W, H = 1500 * K, 960 * K; k = 2 * K
raw = OpenEXR.File(sys.argv[1]).channels()['RGBA'].pixels.astype('f4'); raw = raw if raw.shape[1] == W else cv2.resize(raw, (W, H), interpolation=cv2.INTER_CUBIC); z0 = np.maximum(raw[..., :3], 0); A3 = np.clip(raw[..., 3], 0, 1); YY, XX = np.mgrid[0:H, 0:W].astype('f4'); YY = (YY + .5) / K; XX = (XX + .5) / K; LIGHT = np.array([1., .70, .33], 'f4'); HEAD = 47
def B(a, s): # blur, s in panel units
    s *= K
    if s < 9: return cv2.GaussianBlur(a, (0, 0), s)
    q = 4 if s < 40 else 8; return cv2.resize(cv2.GaussianBlur(cv2.resize(a, (W // q, H // q), interpolation=cv2.INTER_AREA), (0, 0), s / q), (W, H), interpolation=cv2.INTER_LINEAR)
sh = lambda m, dy, dx: cv2.warpAffine(m, np.float32([[1, 0, dx * K], [0, 1, dy * K]]), (W, H))
yv = 1 - .30 * np.clip((np.hypot((XX - 800) / 1.25, YY - 430) - 420) / 520, 0, 1); F = {}
def font(n, s): return F.setdefault((n, s), ImageFont.truetype(f'{HERE}/fonts/Fraunces-{n}.ttf', int(s * k)))
def width(t, s, sp, n='Label'): f = font(n, s); return sum(f.getlength(q) / k + sp for q in t) - sp
class Ink:
    def __init__(g): g.im = Image.new('L', (1500 * k, 960 * k), 0); g.d = ImageDraw.Draw(g.im)
    def text(g, x, y, t, s, sp=1.6, n='Label', a='m', v=255):
        w = width(t, s, sp, n); x = x - w / 2 if a == 'm' else x - w if a == 'r' else x; f = font(n, s)
        for q in t: g.d.text((x * k, y * k), q, fill=v, font=f, anchor='lm'); x += f.getlength(q) / k + sp
        return x
    def line(g, p, w, v=255): g.d.line([(a * k, b * k) for a, b in p], fill=v, width=max(1, int(w * k))); [g.d.ellipse([(a - w / 2) * k, (b - w / 2) * k, (a + w / 2) * k, (b + w / 2) * k], fill=v) for a, b in (p[0], p[-1])]
    def ring(g, x, y, r, w, a0=0, a1=360, v=255): n = max(3, int(abs(a1 - a0) / 1.)); p = [(x + r * math.sin(math.radians(a)), y - r * math.cos(math.radians(a))) for a in np.linspace(a0, a1, n)]; g.line(p, w, v)
    def dot(g, x, y, r, v=255): g.d.ellipse([(x - r) * k, (y - r) * k, (x + r) * k, (y + r) * k], fill=v)
    def out(g): return cv2.resize(np.asarray(g.im), (W, H), interpolation=cv2.INTER_AREA).astype('f4') / 255
gold, dim, lit, glass_ = Ink(), Ink(), Ink(), Ink()
# ---- the picture, brought into the light of the panel, a little towards evening
aces = lambda z: np.clip((z * (2.51 * z + .03)) / (z * (2.43 * z + .59) + .14), 0, 1) ** (1 / 2.2); lut = np.r_[0, np.geomspace(1e-5, 12, 6000)]; back = lambda v: np.interp(v, aces(lut), lut).astype('f4')
SC, X0, Y0 = .932, 30, 84; s_ = SC * K / 2; M = np.float32([[s_, 0, -X0 * SC * K + (s_ - 1) * .5], [0, s_, Y0 * K + (s_ - 1) * .5]]); T = lambda x, y: ((x - X0) * SC, y * SC + Y0); warp = lambda a: cv2.warpAffine(a, M, (W, H), flags=cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE)
pic = np.clip(warp(cv2.imread(f'{HERE}/art/angel.jpg').astype('f4')) / 255, 0, 1)[..., ::-1]; hand = np.clip(warp(cv2.imread(f'{HERE}/art/hand.png', 0).astype('f4')) / 255, 0, 1)
lm = pic.mean(-1, keepdims=True); pic = np.clip((lm + (pic - lm) * 1.10) * .93, 0, 1) ** 1.22; P3 = back(pic * .985); far = np.clip((np.hypot((XX - 770) / 1.15, YY - 470) - 330) / 520, 0, 1)[..., None]; P3 *= (1 - .58 * far ** 1.2) * np.array([1.03, 1., .95], 'f4')
P3 *= (1 - .62 * np.clip(B(sh(A3, 9, 5), 9), 0, 1))[..., None]
# ---- the strings at rest: dead straight, from under the neck to the carved strip of the soundboard; her near hand lies before them
nk = np.array([[866.7, 383.3], [896.7, 388.7], [926.7, 386.7], [960, 376.7], [993.3, 353.3], [1016.7, 330], [1041.7, 301.7], [1063.3, 271.7], [1086.7, 231.7], [1110, 198.3], [1131.7, 175], [1150, 163.3], [1175, 156], [1192, 190]]); XS = [897 + (14.6 + (i - 1) * .285) * i for i in range(18)]; STR = []
for x in XS: y0 = np.interp(x, nk[:, 0], nk[:, 1]) - 15; y1 = 391 + (x - 863) * 1.4115 + 33; y1 = min(y1, 758 - (x - 1123) * 3.05) if x > 1112 else y1; a, b = T(x, y0); STR.append((a, b, T(x, y1)[1]))
keep = 1 - hand; ss = 4; hw = 10 * K
for i, (x, y0, y1) in enumerate(STR):
    r = 1.05 + .65 * i / 17; c = int(round(x * K)); sl = (slice(None), slice(c - hw, c + hw)); u = (np.arange(2 * hw) + c - hw + .5) / K - x; y = YY[:, :1]; m = np.clip((r - np.abs(u)) * K + .5, 0, 1)[None] * np.clip((y - y0) * K, 0, 1) * np.clip((y1 - y) * K, 0, 1) * keep[sl]
    shade = np.exp(-((u - 2.8) / 1.5) ** 2)[None] * ((y > y0 + 3) & (y < y1)) * keep[sl]; P3[sl] *= (1 - .30 * shade)[..., None]
    sheen = .50 + .34 * np.sin(y / 83. + i * .9) + .22 * np.sin(y / 31. + i * 2.1); t_ = u[None] / r; prof = np.clip(.34 + 1.25 * np.exp(-((t_ + .30) / .36) ** 2) + .16 * np.exp(-((t_ - .86) / .16) ** 2) - .22 * np.clip(t_, 0, 1), .10, 1.7); wound = 1 + (.10 if i > 9 else .04) * np.sin(y * (3.1 if i > 9 else 5.2) + 1.3 * t_); l_ = np.clip(sheen + .34, .42, 1.5) * prof * wound * np.clip((y - y0 + 4) / 26, .25, 1); col = np.array([.95, .34, .16]) if i % 7 == 3 else np.array([1.05, .83, .56]); P3[sl] = P3[sl] * (1 - m[..., None]) + m[..., None] * col * (l_ * 1.15)[..., None] # the C strings are red, as on every harp
peg, eye_ = Ink(), Ink()
for x, y0, y1 in STR: peg.dot(x, y0, 2.5); eye_.dot(x, y1, 2.3)
for g_ in (peg, eye_): q = g_.out() * keep; sd = np.clip(sh(q, 1.3, 1.0) - q, 0, 1); hl = np.clip(q - sh(q, 1.2, 1.0), 0, 1); P3 = P3 * (1 - .7 * sd[..., None]) * (1 - q[..., None]) + q[..., None] * np.array((.95, .60, .24)) * (.35 + 1.3 * hl)[..., None]
z = z0 + P3.astype('f4') * (1 - A3[..., None])
# ---- head line
BEADS = [(758, 'SCALE'), (868, 'WHITE KEYS'), (1042, 'MPE')]
for x, t in BEADS: dim.ring(x, HEAD, 7.2, 2.4); lit.ring(x, HEAD, 7.2, 2.4); gold.text(x + 17, HEAD + .5, t, 16, 1.5, a='l')
PX0, PX1 = 1140, 1462; glass_.d.rounded_rectangle([PX0 * k, (HEAD - 20) * k, PX1 * k, (HEAD + 20) * k], 9 * k, fill=255)
# ---- the tablet
mx = 1374; WORDS = []
def block(y, name, rows):
    w = width(name, 14.5, 1.8); gold.text(mx, y, name, 14.5, 1.8); [gold.line([(mx + q * (w / 2 + 12), y), (mx + q * 92, y)], 1.1, 120) for q in (-1, 1)]
    for r_, o_ in enumerate(rows):
        ws = [width(o, 14, 1.) for o in o_]; g = 26; x = mx - (sum(ws) + g * (len(o_) - 1)) / 2
        for o, q in zip(o_, ws): dim.text(x, y + 25 + 23 * r_, o, 14, 1., a='l'); lit.text(x, y + 25 + 23 * r_, o, 14, 1., a='l'); WORDS.append((x + q / 2, y + 25 + 23 * r_, q)); x += q + g
block(560, 'HARP', (('CONCERT', 'CELTIC'),)); block(627, 'OCTAVE', (('0', '-1', '-2'),)); block(694, 'SAG', (('OFF', 'LIGHT'), ('MEDIUM', 'HEAVY'))); block(785, 'TAPE', (('OFF', 'LIGHT'), ('WARM', 'DARK')))
# ---- knobs
NAMES = 'FINGER WARM WOOD RING HALO LIFE TOUCH WIDTH STAGE ROOM SIZE VOLUME'.split(); KP = [(80 + 122 * (i % 3), 521 + 122 * (i // 3)) for i in range(12)]
for n, (x, y) in zip(NAMES, KP): gold.text(x, y - 60, n, 15, 1.4); dim.ring(x, y, 42.6, 1.8, -135, 135, 70); lit.ring(x, y, 42.6, 3.7, -135, 135)
G, D, L, P = gold.out(), dim.out(), lit.out(), glass_.out()
# ---- leaf gold letters: they take the light of the place, are worn, and carry a thin edge
rg = np.random.default_rng(4); n0 = lambda s: (lambda a: a / a.std())(B(rg.normal(size=(H, W)).astype('f4'), s)); wear, w2 = n0(1.1), n0(5.); worn = np.clip(1.25 - .55 * np.clip(wear * .6 + w2 * .7 - .75, 0, 2), .25, 1)
def leaf(z, m, col, gain): e = np.clip(m - sh(m, 1.1, .9), 0, 1); s = np.clip(B(sh(m, 1.6, 1.2), .9) - m, 0, 1); q = m * worn; return (z * (1 - .75 * s[..., None])) * (1 - q[..., None]) + q[..., None] * np.array(col, 'f4') * (gain * (1 + .10 * w2) * yv + .9 * e)[..., None]
glass = B(z, 7) * .05 + np.array([.003, .004, .008], 'f4'); p = P[..., None]; edge = np.clip(cv2.dilate(P, np.ones((2 * K + 1,) * 2)) - P, 0, 1)[..., None]; z = z * (1 - p) + glass * p; z = z * (1 - edge) + edge * np.array([.55, .34, .11], 'f4') * np.clip(1.15 - (YY[..., None] - HEAD) / 40, .4, 2)
z = leaf(z, D * .95, (.52, .36, .19), .62); z = leaf(z, G, (.88, .56, .21), .82)
n = Ink(); n.text(563, HEAD + 1, 'ENGELBERT', 45, 3.2, n='Name'); m = n.out(); bl = B(m, 1.6); nx, ny = -np.gradient(bl, axis=1) * K, -np.gradient(bl, axis=0) * K; rel = np.clip(.62 + 2.6 * (-(nx) * .6 - ny * .8), .12, 2.4); s1 = np.clip(B(sh(m, 3.4, 2.6), 1.8) - m, 0, 1); z = z * (1 - .85 * s1[..., None]); q = m * np.clip(worn + .12, 0, 1); z = z * (1 - q[..., None]) + q[..., None] * np.array([1., .62, .21], 'f4') * (rel * .98)[..., None] + (m - q)[..., None] * np.array([.16, .035, .015], 'f4')
tag = Image.open(f'{HERE}/../../res/swtdr34mz-tag.png').convert('RGBA'); tw = 236 * K; tag = tag.resize((tw, round(tag.height * tw / tag.width)), Image.LANCZOS); t = np.zeros((H, W), 'f4'); y0 = HEAD * K - tag.height // 2; t[y0:y0 + tag.height, 40 * K:40 * K + tw] = np.asarray(tag)[..., 3] / 255.; z = leaf(z, t, (.88, .56, .21), .82)
# ---- light: a white-hot middle, a warm glow that falls on everything around
grain = rg.normal(size=(H, W, 1)).astype('f4') * .004
def save(z, name): Image.fromarray((np.clip(aces(np.maximum(z, 0)) + grain, 0, 1) * 255 + .5).astype('u1')).save(f'{OUT}/{name}', quality=91, subsampling=0)
save(z, 'panel.jpg'); src = L[..., None] * LIGHT; l = z.copy()
for r_, g_ in ((3, .50), (9, .34), (26, .17), (70, .06)): b = B(src, r_); l += b * g_ * (1 + 3 * z / (z + .15) * (r_ > 8))
l = l * (1 - L[..., None] * .9) + L[..., None] * np.array([1.9, 1.42, .82], 'f4') * 1.15; save(l, 'lit.jpg')
hx, hy, hx1, hy1 = 780, 420, 1130, 620; Image.fromarray((hand[hy * K:hy1 * K, hx * K:hx1 * K] * 255 + .5).astype('u1')).save(f'{OUT}/hand.png'); assert hand[:hy * K, hx * K:hx1 * K].max() < .02 and hand[hy1 * K:, hx * K:hx1 * K].max() < .6
f = lambda v: ', '.join('%.2ff' % q for q in v); open(f'{HERE}/../../src/Keys.h', 'w').write('''/* made by tools/design/compose.py: where things are on the panel */
#pragma once
static constexpr float HEAD_Y = %.1ff, KNOB_X[12] = { %s }, KNOB_Y[12] = { %s }, BEAD_X[3] = { %s }, WORD_X[13] = { %s }, WORD_Y[13] = { %s }, WORD_W[13] = { %s },
    STRING_X[18] = { %s }, STRING_TOP[18] = { %s }, STRING_END[18] = { %s }, HAND_X = %d, HAND_Y = %d, HAND_W = %d, HAND_H = %d;
''' % (HEAD, f(a for a, b in KP), f(b for a, b in KP), f(a for a, b in BEADS), f(q[0] for q in WORDS), f(q[1] for q in WORDS), f(q[2] for q in WORDS), f(q[0] for q in STR), f(q[1] for q in STR), f(q[2] for q in STR), hx, hy, hx1 - hx, hy1 - hy)); print(open(f'{HERE}/../../src/Keys.h').read())
