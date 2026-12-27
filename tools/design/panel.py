"""What stands around the picture: a lintel, a board for the knobs, a tablet for the words, of dark marble and gold; the knobs turned from the angel's marble.
python3 panel.py OUT.exr PERCENT SAMPLES [x y w h]      100 panel units = 1; empty (alpha 0) where the picture shows"""
import sys, os; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import numpy as np, common as C; from common import *
from scipy import ndimage as nd
out, pct, spp = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); s = C.reset(8); s.view_settings.view_transform = 'Raw'; s.view_settings.look = 'None'; rng = np.random.default_rng(12); DIST = 34.
U = lambda px, py, z=0.: np.array([(px - 750) / 100 * (1 - z / DIST), (480 - py) / 100 * (1 - z / DIST), z])
N_ = lambda nt, k: nt.nodes.new('ShaderNode' + k); fine = pct > 60
class G: # little words for shader arithmetic
    def __init__(g, m): m.use_nodes = True; g.nt = m.node_tree; g.L = g.nt.links.new; g.b = g.nt.nodes['Principled BSDF']; g.P = N_(g.nt, 'TexCoord').outputs['Object']
    def put(g, v, i): g.L(v, i) if hasattr(v, 'links') else setattr(i, 'default_value', (*v, 1) if isinstance(v, tuple) else v)
    def noise(g, sc, det=5, ro=.6, k=(1, 1, 1), dist=0., P=None): mp = N_(g.nt, 'Mapping'); mp.inputs['Scale'].default_value = k; g.L(P or g.P, mp.inputs[0]); n = N_(g.nt, 'TexNoise'); n.inputs['Scale'].default_value = sc; n.inputs['Detail'].default_value = det; n.inputs['Roughness'].default_value = ro; n.inputs['Distortion'].default_value = dist; g.L(mp.outputs[0], n.inputs['Vector']); return n.outputs['Fac']
    def rg(g, v, a, b, c=0., d=1.): q = N_(g.nt, 'MapRange'); [setattr(q.inputs[i + 1], 'default_value', w) for i, w in enumerate((a, b, c, d))]; g.L(v, q.inputs[0]); return q.outputs[0]
    def m(g, op, a, b=0.): q = N_(g.nt, 'Math'); q.operation = op; g.put(a, q.inputs[0]); g.put(b, q.inputs[1]); return q.outputs[0]
    def mix(g, f, a, b, mode='MIX'): q = N_(g.nt, 'Mix'); q.data_type = 'RGBA'; q.blend_type = mode; q.clamp_factor = True; g.put(f, q.inputs[0]); g.put(a, q.inputs[6]); g.put(b, q.inputs[7]); return q.outputs[2]
    def attr(g, n): q = N_(g.nt, 'Attribute'); q.attribute_name = n; return q.outputs['Fac']
    def ao(g, d, inside=False): q = N_(g.nt, 'AmbientOcclusion'); q.inputs['Distance'].default_value = d; q.samples = 6; q.inside = inside; return q.outputs['AO']
    def cell(g, sc, k=(1, 1, 1), feat='DISTANCE_TO_EDGE', warp=.0): 
        mp = N_(g.nt, 'Mapping'); mp.inputs['Scale'].default_value = k; P = g.P
        if warp: n = N_(g.nt, 'TexNoise'); n.inputs['Scale'].default_value = sc * .7; g.L(g.P, n.inputs['Vector']); a = N_(g.nt, 'VectorMath'); a.operation = 'MULTIPLY_ADD'; a.inputs[1].default_value = (warp,) * 3; g.L(n.outputs['Color'], a.inputs[0]); g.L(g.P, a.inputs[2]); P = a.outputs[0]
        g.L(P, mp.inputs[0]); v = N_(g.nt, 'TexVoronoi'); v.feature = feat; v.inputs['Scale'].default_value = sc; g.L(mp.outputs[0], v.inputs['Vector']); return v.outputs['Distance' if feat != 'F1' else 'Color']
    def bump(g, h, st, d, to='Normal', nxt=None): q = N_(g.nt, 'Bump'); q.inputs['Strength'].default_value = st; q.inputs['Distance'].default_value = d; g.L(h, q.inputs['Height']); g.L(q.outputs[0], g.b.inputs[to]); nxt and g.L(nxt, q.inputs['Normal']); return q.outputs[0]
    def set(g, **k): [g.put(v, g.b.inputs[n.replace('_', ' ')]) for n, v in k.items()]
def gilt(name, wear=.5, sc=1., rough=.27, dust=.5, col=(1., .60, .185)):
    """leaf gold on red clay on chalk on limewood: rubbed through where hands and cloths came, dark in the depth, dust where it can lie"""
    m = bpy.data.materials.new(name); g = G(m); big, mid, small = g.noise(1.7 * sc, 5, .6), g.noise(9 * sc, 7, .68), g.noise(46 * sc, 4, .6); cav = g.ao(.16 / sc); edge = g.ao(.075 / sc, True)
    w = g.m('ADD', g.m('ADD', g.m('MULTIPLY', big, .55), g.m('MULTIPLY', mid, .62)), g.m('ADD', g.m('MULTIPLY', small, .16), g.m('MULTIPLY', g.m('SUBTRACT', 1., edge), .55))); w = g.m('SUBTRACT', w, g.m('MULTIPLY', g.m('SUBTRACT', 1., cav), .5))
    red = g.rg(w, .955 - .16 * wear, 1.0 - .16 * wear); raw = g.rg(w, 1.085 - .16 * wear, 1.11 - .16 * wear); leaf = g.cell(3.1 * sc, feat='F1'); sx = N_(g.nt, 'SeparateColor'); g.L(leaf, sx.inputs[0])
    c = g.mix(g.rg(sx.outputs[0], 0, 1, 0, .35), col, (.86, .43, .10)); c = g.mix(g.rg(small, .5, .72, 0, .35), c, (.60, .25, .05)); c = g.mix(red, c, (.27, .045, .018)); c = g.mix(raw, c, g.mix(g.rg(mid, .4, .6), (.60, .50, .36), (.33, .185, .085))); c = g.mix(g.rg(cav, .22, .80, .93, 0.), c, (.030, .012, .005))
    ge = N_(g.nt, 'NewGeometry'); sp = N_(g.nt, 'SeparateXYZ'); g.L(ge.outputs['Normal'], sp.inputs[0]); du = g.m('MULTIPLY', g.m('MULTIPLY', g.rg(sp.outputs[1], .15, .9), g.rg(mid, .35, .62)), dust * .55); c = g.mix(du, c, (.36, .31, .25))
    ck = g.m('MULTIPLY', g.rg(g.cell(1.15 * sc, warp=.30 / sc), .002, .010, 1., 0.), g.rg(big, .47, .55)); c = g.mix(g.m('MULTIPLY', ck, .9), c, (.035, .012, .006)); matt = g.m('MAXIMUM', g.m('MAXIMUM', red, du), ck); g.set(Base_Color=c, Metallic=g.m('SUBTRACT', 1., g.m('MINIMUM', 1., matt)), Roughness=g.m('ADD', g.m('ADD', g.rg(mid, .3, .7, rough - .09, rough + .12), g.m('MULTIPLY', matt, .4)), g.rg(cav, .3, .9, .25, 0.)))
    g.bump(g.m('SUBTRACT', g.m('ADD', g.m('MULTIPLY', small, .30), g.m('MULTIPLY', mid, .8)), g.m('ADD', g.m('MULTIPLY', ck, .9), g.m('ADD', g.m('MULTIPLY', red, .22), g.m('MULTIPLY', raw, .5)))), .42, .016 / sc); return m
def stone(name, base, light, vein, gold=0., sc=1., rough=.16, seed=0., sss=0.):
    """polished marble: clouds, long veins that branch, a few of them filled with gold"""
    m = bpy.data.materials.new(name); g = G(m); mv = N_(g.nt, 'VectorMath'); mv.inputs[1].default_value = (seed * 3.1, seed * 1.7, seed * 2.3); g.L(g.P, mv.inputs[0]); g.P = mv.outputs[0]
    cl = g.noise(.55 * sc, 9, .68, (1, 1.5, 1), .8); fi = g.noise(3.4 * sc, 8, .7); sm = g.noise(30 * sc, 4, .6)
    def veins(f, k, d, w): n = g.noise(f * sc, 7, .56, k, d); return g.rg(g.m('ABSOLUTE', g.m('SUBTRACT', n, .5)), 0., w, 1., 0.)
    v1 = g.m('MULTIPLY', veins(.50, (.8, 1.7, 1), 1.5, .010), g.rg(cl, .47, .64)); v2 = g.m('MULTIPLY', veins(1.5, (1, 1.4, 1), 1.1, .014), g.rg(fi, .42, .62)); v3 = g.m('MULTIPLY', veins(.33, (1.5, .8, 1), 1.8, .055), .55)
    c = g.mix(g.rg(cl, .30, .70), base, light); c = g.mix(g.rg(fi, .45, .8, 0, .45), c, light); c = g.mix(g.m('MULTIPLY', v3, .5), c, vein); c = g.mix(g.m('MULTIPLY', v2, .55), c, vein); au = g.m('MULTIPLY', v1, gold); c = g.mix(g.m('MULTIPLY', v1, .85), c, vein if not gold else (.80, .47, .15))
    g.set(Base_Color=c, Metallic=au, Roughness=g.m('ADD', g.rg(fi, .3, .7, rough - .05, rough + .07), g.m('MULTIPLY', v1, .12)), Coat_Weight=.35 if sss else .12, Coat_Roughness=.06)
    if sss: g.set(Subsurface_Weight=sss); g.b.inputs['Subsurface Radius'].default_value = (.07, .045, .025)
    g.bump(g.m('SUBTRACT', g.m('MULTIPLY', sm, .06), g.m('MULTIPLY', v1, .35)), .25, .012); return m
def sheet(V, m, name, atts={}, wrap=False, turn=None): # rows x columns x 3; its face must look at us, or the gold takes its front for a hollow
    if turn if turn is not None else not wrap: V = V[::-1]; atts = {k: np.asarray(w)[::-1] for k, w in atts.items()}
    ny, nx = V.shape[:2]; me = bpy.data.meshes.new(name); me.vertices.add(ny * nx); me.vertices.foreach_set('co', V.reshape(-1).astype('f4')); c = np.arange(nx if wrap else nx - 1); r = np.arange(ny - 1)[:, None] * nx; i, j = (r + c).ravel(), (r + (c + 1) % nx).ravel(); q = np.stack([i, j, j + nx, i + nx], 1)
    me.loops.add(q.size); me.loops.foreach_set('vertex_index', q.ravel().astype('i4')); me.polygons.add(len(q)); me.polygons.foreach_set('loop_start', np.arange(0, q.size, 4, dtype='i4')); me.update(); me.polygons.foreach_set('use_smooth', np.ones(len(q), bool))
    for k, w in atts.items(): a = me.attributes.new(k, 'FLOAT', 'POINT'); a.data.foreach_set('value', np.asarray(w, 'f4').ravel())
    o = bpy.data.objects.new(name, me); s.collection.objects.link(o); o.data.materials.append(m); return o
def tube(P, r, m, n=10, name='tube'): # P: points x 3, r: number or one per point
    P = np.asarray(P, float); T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); A = np.cross(T, [0, 0, 1.]); bad = np.linalg.norm(A, axis=1) < 1e-3; A[bad] = [1, 0, 0]; A /= np.linalg.norm(A, axis=1, keepdims=True); B = np.cross(T, A); a = np.linspace(0, 2 * np.pi, n, endpoint=False); r = np.broadcast_to(r, len(P)); return sheet(P[:, None] + r[:, None, None] * (np.cos(a)[None, :, None] * A[:, None] + np.sin(a)[None, :, None] * B[:, None]), m, name, wrap=True)
def spline(pts, n): from scipy.interpolate import CubicSpline; p = np.array(pts, float); d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]; return CubicSpline(d / d[-1], p)(np.linspace(0, 1, n))
rad_ = math.radians
GOLD, GFINE = gilt('gold', .30, 1.2, .22, .4, (1., .62, .24)), gilt('goldfine', .28, 1.8, .22, .4, (1., .62, .24)); DARK = stone('dark', (.0085, .0100, .0135), (.030, .034, .043), (.17, .165, .16), 1., 1., .15)

rad_ = math.radians
def ledge(y0, y1, zf, fn, m, nx=None): # a long carved strip; fn(X, v) -> height, v 0 at the top .. 1
    nx = nx or (3000 if fine else 1500); xs = np.linspace(-7.9, 7.9, nx); v = np.linspace(0, 1, 60 if fine else 36)[:, None]; H = fn(xs[None], v); yy = U(0, y0)[1] + (U(0, y1)[1] - U(0, y0)[1]) * v; return sheet(np.stack([xs + 0 * v, yy + 0 * xs, zf + H], -1), m, 'ledge')
rn = lambda v, c, w: np.sqrt(np.clip(1 - ((v - c) / w) ** 2, 0, 1))
def pearls(x, v): p = .155; c = (x / p) % 1 - .5; d2 = (c * p / .066) ** 2 + ((v - .60) * .20 / .066) ** 2; h = np.sqrt(np.clip(1 - d2, 0, 1)) * .085; return np.maximum(np.maximum(h, rn(v, .10, .12) * .13), rn(v, 1.02, .10) * .05) - .5 * (v <= 0)
def leaves(x, v): # a row of acanthus tongues with darts between them
    p = .40; c = ((x / p) % 1 - .5) * 2; u = np.clip((v - .20) / .72, 0, 1); w = np.sqrt(np.clip(1 - u ** 2.4, 0, 1)) * .80 + 1e-3; q = np.abs(c) / w; body = np.where((q < 1) & (v > .18), np.sqrt(np.clip(1 - q ** 2.6, 0, 1)), 0); rib = -.035 * np.exp(-(((q * 3.0 - u * 1.4) % 1 - .5) / .16) ** 2) * (q < .93) * (q > .1); mid = .030 * np.exp(-(c / .07) ** 2) * (body > 0); h = body * (.13 + .05 * np.sin(np.pi * u)) + (rib + mid) * (body > .15); c2 = ((x / p + .5) % 1 - .5) * 2; dart = np.clip(1 - np.abs(c2) / (.13 * (1.15 - .8 * (1 - u)) + 1e-3), 0, 1) * .085 * (v > .25); return np.maximum(np.maximum(h, dart), rn(v, .08, .10) * .16) + .02 - .6 * (v >= 1)

def slab(y0, y1, z, m=DARK, z0=0.): return box(0, (U(0, y0, z)[1] + U(0, y1, z)[1]) / 2, (z + z0) / 2, 16.4, U(0, y0, z)[1] - U(0, y1, z)[1], z - z0, m, .035)
def flip(y0, y1, zf, fn, m): return ledge(y0, y1, zf, lambda X, v: fn(X, 1 - v), m)
def feather(base, ang, L, W, m=GOLD, tip=.62, bend=0., lift=.10, seed=0, dens=9.):
    """a carved feather: a keel, the barbs cut in slanting lines, a few splits. base: where it grows (x y z), ang: where it points"""
    q = np.random.default_rng(seed + 100); NU, NV = (170, 45) if fine else (80, 25); u = np.linspace(0, 1, NU)[:, None]; v = np.linspace(-1, 1, NV)[None]; w = np.minimum(1, (u / .16 + .16)) ** .7 * np.where(u > tip, np.sqrt(np.clip(1 - ((u - tip) / (1 - tip + 1e-3)) ** 2.2, 0, 1)), 1) * (.80 + .20 * u); a = np.abs(v)
    ph = u * L * dens - a * 1.15 * W * dens * .8; g = (ph + .25 * np.sin(u * 9 + seed)) % 1; cut = -.016 * np.exp(-((g - .5) / .16) ** 2) * np.clip((a - .10) / .12, 0, 1); z = .10 * W / .3 * (1 - a ** 2.2) * .55 + cut + .030 * np.exp(-(v / .085) ** 2) * (1.1 - u) - .05 * np.clip((a - .86) / .14, 0, 1) ** 2 - .05 * np.clip((u - .97) / .03, 0, 1)
    for _ in range(q.integers(1, 4)): su, sd = q.uniform(.3, .85), q.choice([-1, 1]); f = su - (a - .4) * -.30 * W / L * 2; z = z - .055 * np.exp(-((u - f) / (.006 + .012 * a)) ** 2) * np.clip((a - .45) / .3, 0, 1) * (v * sd > 0)
    s_ = u * L; b = bend * u ** 2 * L; xl, yl = s_ + 0 * v, b + v * w * W; c_, s__ = math.cos(ang), math.sin(ang); zz = base[2] + z + lift * np.sin(np.pi * np.minimum(u * .8, 1)) + 0 * v; return sheet(np.stack([base[0] + xl * c_ - yl * s__, base[1] + xl * s__ + yl * c_, zz], -1), m, 'feather')
WHITE = stone('white', (.60, .52, .42), (.86, .80, .70), (.34, .27, .20), 0., .9, .24, 3., .16)
slab(-30, 84, .55); flip(76, 97, .55, pearls, GFINE)
def frame(x0, y0, x1, y1, z, r): p = [(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)]; [tube([(*p[i], z), ((p[i][0] + p[i + 1][0]) / 2, (p[i][1] + p[i + 1][1]) / 2, z), (*p[i + 1], z)], r, GFINE, 12, 'frame') for i in range(4)]; [link(lathe([(math.sin(t) * r * 1.9, -math.cos(t) * r * 1.9) for t in np.linspace(.1, 3.04, 14)], GFINE, 24), 'knot', None, (*q_, z)) for q_ in p[:4]]

def tablet(x0, y0, x1, y1, z=.34):
    a_, b_ = U(x0, y0, z), U(x1, y1, z); box((a_[0] + b_[0]) / 2, (a_[1] + b_[1]) / 2, z / 2, b_[0] - a_[0], a_[1] - b_[1], z, DARK, .04); frame(a_[0], a_[1], b_[0], b_[1], z, .038); frame(a_[0] + .068, a_[1] - .068, b_[0] - .068, b_[1] + .068, z - .002, .008)
tablet(20, 436, 384, 946); tablet(1264, 410, 1484, 872)
Z0 = .34; KP = [(80 + 122 * c, 521 + 122 * r) for r in range(4) for c in range(3)]
groove = mat('groove', (.003, .0035, .005), .35, 0, .1, 60); bead = lathe([(.0165 * math.sin(t), .0165 * (1 - math.cos(t))) for t in np.linspace(.05, math.pi - .05, 9)], GFINE, 14)
def collar(n=26, r0=.375, r1=.452): # a wreath of pointed leaves around the foot
    N, M = 1040, 34; th = np.arange(N) / N * 2 * np.pi; u = np.linspace(0, 1, M)[:, None]; c = ((th * n / (2 * np.pi)) % 1 - .5)[None] * 2; w = np.sqrt(np.clip(1 - u ** 2.0, 0, 1)) * .96 + 1e-3; q = np.abs(c) / w; b = np.where(q < 1, np.sqrt(np.clip(1 - q ** 2.2, 0, 1)), 0); h = b * (.075 * (1 - .55 * u)) + .020 * np.exp(-(c / .10) ** 2) * (b > 0) - .05 * (b <= 0); r = r0 + (r1 - r0) * u; return np.stack([r * np.cos(th)[None], r * np.sin(th)[None], .035 + h + .06 * (1 - u)], -1)
CV = collar()
for i, (kx, ky) in enumerate(KP):
    before = set(bpy.data.objects); c = U(kx, ky, Z0); mk = stone('white%d' % i, (.64, .545, .455), (.84, .765, .685), (.32, .24, .18), 0., 2.6, .20, i + 1., .12); body = lathe([(.372, .0), (.372, .17), (.366, .215), (.350, .240), (.333, .252), (.322, .30), (.330, .37), (.327, .44), (.312, .49), (.286, .520), (.262, .528), (.246, .520), (.232, .512), (.214, .514), (.13, .524), (.05, .527)], mk, 120, sharp=60); link(body, 'knob', None, tuple(c), (rad_(rng.uniform(-.7, .7)), rad_(rng.uniform(-.7, .7)), rng.uniform(0, 6)))
    o = sheet(CV, GFINE, 'collar', wrap=True, turn=True); o.location = tuple(c); o.rotation_euler = (0, 0, rng.uniform(0, 1))
    link(lathe([(.336, .235), (.348, .240), (.3535, .250), (.348, .262), (.334, .266)], GFINE, 96), 'wire', None, tuple(c)); link(lathe([(.462, -.03), (.462, .012), (.468, .022), (.476, .024), (.483, .012), (.483, -.03)], GFINE, 120), 'lip', None, tuple(c)); link(lathe([(.545, -.03), (.545, .014), (.552, .028), (.562, .032), (.572, .028), (.579, .014), (.579, -.03)], GFINE, 120), 'lip2', None, tuple(c))
    me = bpy.data.meshes.new('gr'); bm = bmesh.new(); bmesh.ops.create_circle(bm, cap_ends=True, radius=.55, segments=96); bm.to_mesh(me); bm.free(); link(me, 'groove', groove, (c[0], c[1], Z0 + .004))
    for o in set(bpy.data.objects) - before: o.scale = (.84,) * 3; o.location = (c[0], c[1], Z0 + (o.location.z - Z0) * .84)
world((.060, .058, .062), .5); area((13, 9.5, 9), (2, .5, .5), 3.2, 3.2, 3000, (1., .76, .48)); area((-12, 9.5, 9.5), (-2, .5, 0), 3, 3, 1500, (1., .84, .64)); area((0, 11, 4), (0, 0, 0), 14, 1.0, 260, (.70, .80, 1.)); area((-1, -9.5, 6), (-1, -2.5, 0), 11, 2, 110, (1., .72, .45)); s.render.film_transparent = True
wn = s.world.node_tree; bg = wn.nodes['Background']; b2 = wn.nodes.new('ShaderNodeBackground'); gl = wn.nodes.new('ShaderNodeLightPath'); mx = wn.nodes.new('ShaderNodeMixShader'); tc = wn.nodes.new('ShaderNodeTexCoord'); nz = wn.nodes.new('ShaderNodeTexNoise'); nz.inputs['Scale'].default_value = 2.2; cr = wn.nodes.new('ShaderNodeValToRGB'); cr.color_ramp.elements[0].position = .38; cr.color_ramp.elements[0].color = (.05, .045, .045, 1); cr.color_ramp.elements[1].position = .68; cr.color_ramp.elements[1].color = (1., .78, .52, 1)
wl = wn.links.new; wl(tc.outputs['Generated'], nz.inputs['Vector']); wl(nz.outputs['Fac'], cr.inputs[0]); wl(cr.outputs[0], b2.inputs[0]); b2.inputs[1].default_value = .72; wl(gl.outputs['Is Glossy Ray'], mx.inputs[0]); wl(bg.outputs[0], mx.inputs[1]); wl(b2.outputs[0], mx.inputs[2]); wl(mx.outputs[0], wn.nodes['World Output'].inputs[0]); 
ca = bpy.data.cameras.new('c'); ca.sensor_width = 36; ca.lens = 36 * DIST / 15; co = bpy.data.objects.new('c', ca); s.collection.objects.link(co); co.location = (0, 0, DIST); s.camera = co; ca.clip_end = 100
r = s.render; r.resolution_x, r.resolution_y, r.resolution_percentage = 1500, 960, pct; r.image_settings.file_format = 'OPEN_EXR'; r.image_settings.color_depth = '16'
if len(sys.argv) > 7: x, y, w, h = map(float, sys.argv[4:8]); r.use_border = r.use_crop_to_border = True; r.border_min_x, r.border_max_x, r.border_min_y, r.border_max_y = x / 1500, (x + w) / 1500, 1 - (y + h) / 960, 1 - y / 960
s.cycles.use_adaptive_sampling = True; s.cycles.adaptive_threshold = .03; go(out, spp)
