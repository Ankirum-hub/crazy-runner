# Crazy Runner - builds every 3D model and exports it for the game.
#
#   blender --background --factory-startup --python-exit-code 1 --python tools/build_models.py
#
# Output: src/gen/meshes.h, src/gen/meshes.c, docs/preview/*.png
#
# The cel-shading is baked: each face gets one of 3 tones from a fixed light and the ink
# outline is an inflated, inside-out copy of the part. The consoles therefore draw plain
# vertex colours with back-face culling: no lights, no textures.
#
# Game space: x right, y up, z forward, metres, origin on the ground at the model's centre.
import bpy, bmesh, math, os, sys
from mathutils import Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(ROOT, "src", "gen")
PREVIEW = os.path.join(ROOT, "docs", "preview")

PAINT = "PAINT"  # recoloured at load time by the game
C = dict(
    white=(244, 244, 236), cream=(255, 238, 200), black=(34, 30, 46), tyre=(42, 38, 54),
    glass=(70, 110, 168), glass_hi=(150, 205, 240), hub=(214, 218, 230), grey=(140, 144, 160),
    dark=(74, 72, 92), chrome=(224, 230, 240), red=(236, 44, 52), deepred=(150, 22, 44),
    orange=(255, 142, 32), yellow=(255, 212, 48), gold=(255, 186, 24), blue=(38, 92, 220),
    green=(24, 140, 92), leaf=(74, 176, 92), pink=(255, 150, 186), trunk=(110, 70, 66),
    wood=(196, 140, 84), lamp=(255, 246, 190), police=(30, 34, 56), bed=(96, 98, 118),
    wall1=(206, 150, 158), wall2=(122, 122, 178), wall3=(232, 196, 160),
    win=(255, 226, 130), win2=(70, 74, 128), cyan=(60, 226, 232), magenta=(246, 60, 170),
)
INK = (22, 16, 34)
LIGHT = Vector((-0.45, 0.80, -0.55)).normalized()  # from behind-left: the player sees rears


def tone(rgb, t):
    """Same formula as tone_color() in src/core/view.c."""
    if t == 2:
        return rgb
    k, tint = ((0.80, (6, 0, 16)) if t == 1 else (0.56, (10, 0, 30)))
    return tuple(min(255, int(c * k) + a) for c, a in zip(rgb, tint))


class Model:
    def __init__(self, name):
        self.name, self.v, self.i, self.lut = name, [], [], {}

    def vert(self, p, rgba):
        k = (round(p[0], 4), round(p[1], 4), round(p[2], 4)) + tuple(rgba)
        if k not in self.lut:
            self.lut[k] = len(self.v)
            self.v.append(k)
        return self.lut[k]

    def part(self, pts, faces, mats, ink=0.035):
        """pts in game space, closed polyhedron; mats: one name or one per face."""
        bm = bmesh.new()
        vs = [bm.verts.new((p[0], p[2], p[1])) for p in pts]  # swap y/z for Blender
        for n, f in enumerate(faces):
            bf = bm.faces.new([vs[k] for k in f])
            bf.material_index = n
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.normal_update()
        names = [mats] * len(faces) if isinstance(mats, str) else list(mats)
        g = lambda co: (co[0], co[2], co[1])
        hull = {}
        if ink:
            for v in bm.verts:  # push each face plane out by `ink`
                n = Vector()
                for f in v.link_faces:
                    if all(f.normal.dot(o) < 0.99 for o in hull.get("n", [])):
                        n += f.normal
                n = n.normalized() if n.length > 1e-6 else Vector((0, 0, 1))
                worst = min((n.dot(f.normal) for f in v.link_faces), default=1)
                hull[v] = v.co + n * (ink / max(0.5, worst))
        for f in bm.faces:
            m = names[f.material_index]
            d = Vector(g(f.normal)).dot(LIGHT)
            t = 2 if d > 0.35 or self.name == "COIN" else 1 if d > -0.15 else 0
            if m == PAINT:
                rgba = (200, 200, 200, 250 + t)
            else:
                if m in ("lamp", "win", "cyan", "magenta", "red"):
                    t = max(t, 2)  # glowing things are never in shade
                rgba = tone(C[m], t) + (255,)
            c = list(f.verts)
            for k in range(1, len(c) - 1):
                self.i += [self.vert(g(q.co), rgba) for q in (c[0], c[k], c[k + 1])]
                if ink:
                    self.i += [self.vert(g(hull[q]), INK + (255,)) for q in (c[0], c[k + 1], c[k])]
        bm.free()

    # --- shapes -----------------------------------------------------------------
    def box(self, x0, x1, y0, y1, z0, z1, mat, ink=0.035, top=(0, 0, 0)):
        """top = (inset x, inset rear, inset front) applied to the upper face."""
        ix, ir, fr = top
        p = [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1),
             (x0 + ix, y1, z0 + ir), (x1 - ix, y1, z0 + ir), (x1 - ix, y1, z1 - fr), (x0 + ix, y1, z1 - fr)]
        f = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        self.part(p, f, mat, ink)

    def sym(self, x0, x1, *a, **k):
        self.box(x0, x1, *a, **k)
        self.box(-x1, -x0, *a, **k)

    def loft(self, stations, mat, ink=0.035, caps=None):
        """stations: list of (z, [(x, y), ...]) with right-side points bottom to top; mirrored."""
        n = len(stations[0][1])
        pts, faces, mats = [], [], []
        for z, ring in stations:
            pts += [(x, y, z) for x, y in ring] + [(-x, y, z) for x, y in reversed(ring)]
        r = 2 * n
        for s in range(len(stations) - 1):
            for k in range(r):
                a, b = s * r + k, s * r + (k + 1) % r
                faces.append((a, b, b + r, a + r))
                side = min(k, r - 2 - k) if k < r - 1 else -1  # -1 = underside, n-1 = top
                mats.append(mat(side, s) if callable(mat) else mat)
        last = (len(stations) - 1) * r
        faces += [tuple(range(r)), tuple(last + k for k in range(r))]
        cm = caps or (mat if isinstance(mat, str) else mat(0, 0))
        mats += [cm, cm]
        self.part(pts, faces, mats, ink)

    def cyl(self, axis, cx, cy, cz, r, half, mat, n=12, ink=0.03, side=None, r2=None):
        r2 = r if r2 is None else r2
        pts = []
        for s, rad in ((-half, r), (half, r2)):
            for k in range(n):
                a = 2 * math.pi * (k + 0.5) / n
                u, w = rad * math.cos(a), rad * math.sin(a)
                pts.append({"x": (cx + s, cy + w, cz + u), "z": (cx + u, cy + w, cz + s),
                            "y": (cx + u, cy + s, cz + w)}[axis])
        faces = [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)]
        faces += [tuple(range(n)), tuple(range(n, 2 * n))]
        self.part(pts, faces, [side or mat] * n + [mat, mat], ink)

    def wheels(self, x, zs, r, w=0.12, hub="hub", arch=True, n=12):
        for z in zs:
            for s in (-1, 1):
                if arch:
                    self.cyl("x", s * (x - 0.05), r, z, r + 0.07, 0.06, "black", n, ink=0)
                self.cyl("x", s * x, r, z, r, w, "tyre", n, ink=0.02)
                self.cyl("x", s * (x + w), r, z, r * 0.62, 0.02, hub, 8, ink=0)
                self.cyl("x", s * (x + w + 0.02), r, z, r * 0.2, 0.02, "dark", 6, ink=0)


MODELS = []


def model(name):
    m = Model(name)
    MODELS.append(m)
    return m


# --- ANKI Horizon 31 ---------------------------------------------------------------
# An 80s Japanese box coupe pushed into caricature: ruler-straight body, huge box flares,
# deep chin, oversized wing and four round rear lamps. No real badge or exact panel.
def coupe(m, paint, lower, police=False):
    W = 0.80
    ring = lambda w, yb, ym, yt: [(w - 0.05, yb), (w, ym), (w - 0.06, yt)]
    m.loft([
        (-2.15, ring(W - 0.02, 0.36, 0.62, 0.88)),
        (-2.02, ring(W, 0.26, 0.62, 0.93)),
        (-1.10, ring(W, 0.22, 0.62, 0.92)),
        (0.62, ring(W, 0.22, 0.60, 0.87)),
        (1.95, ring(W, 0.24, 0.55, 0.74)),
        (2.16, ring(W - 0.05, 0.30, 0.52, 0.68)),
    ], lambda side, s: lower if side <= 0 else paint, caps=paint)
    # Greenhouse: glass block, then roof and pillars in body colour
    m.loft([
        (-1.42, [(0.68, 0.88), (0.67, 0.90)]),
        (-0.82, [(0.70, 0.88), (0.56, 1.29)]),
        (0.10, [(0.70, 0.86), (0.56, 1.30)]),
        (0.80, [(0.68, 0.84), (0.66, 0.86)]),
    ], "glass")
    m.box(-0.60, 0.60, 1.27, 1.345, -0.90, 0.16, paint, top=(0.05, 0.05, 0.05))
    for s in (-1, 1):  # thick rear pillar
        pts = [(s * 0.715, 0.88, -1.40), (s * 0.725, 0.88, -0.72), (s * 0.59, 1.30, -0.62), (s * 0.59, 1.30, -0.88),
               (s * 0.60, 0.88, -1.40), (s * 0.60, 0.88, -0.72), (s * 0.48, 1.30, -0.62), (s * 0.48, 1.30, -0.88)]
        f = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        m.part(pts, f, paint, 0.02)
        m.box(s * 0.80 - 0.09, s * 0.80 + 0.09, 0.90, 1.02, 0.42, 0.58, paint, 0.02)  # mirrors
    # Box flares, skirts, chin
    for z in (-1.30, 1.32):
        for s in (-1, 1):
            x0, x1 = sorted((s * 0.74, s * 0.87))
            m.box(x0, x1, 0.60, 0.74, z - 0.46, z + 0.46, paint, 0.02, top=(0.03, 0.12, 0.12))
    m.sym(0.74, 0.84, 0.17, 0.31, -0.82, 0.84, lower, 0.02)
    m.box(-0.80, 0.80, 0.15, 0.32, 2.02, 2.28, lower, 0.025, top=(0.02, 0, 0.06))
    m.box(-0.76, 0.76, 0.20, 0.36, -2.24, -2.05, lower, 0.025)
    m.wheels(0.76, (-1.30, 1.32), 0.31)
    # Rear face: the part the player looks at all game long
    m.box(-0.74, 0.74, 0.56, 0.80, -2.20, -2.10, "black", 0)
    if police:
        m.sym(0.34, 0.72, 0.60, 0.76, -2.23, -2.15, "red", 0)
    else:
        for x in (0.62, 0.36):
            for s in (-1, 1):
                m.cyl("z", s * x, 0.68, -2.21, 0.115, 0.03, "red", 10, ink=0)
                m.cyl("z", s * x, 0.68, -2.245, 0.05, 0.01, "orange", 8, ink=0)
    m.box(-0.19, 0.19, 0.60, 0.76, -2.23, -2.19, "white", 0)  # plate
    m.box(-0.12, 0.12, 0.65, 0.71, -2.245, -2.22, "green", 0)
    for x in (0.44, 0.60):
        m.cyl("z", x, 0.25, -2.27, 0.055, 0.07, "chrome", 8, ink=0.012)
    # Nose
    m.box(-0.70, 0.70, 0.47, 0.64, 2.10, 2.19, "black", 0)
    m.sym(0.38, 0.68, 0.49, 0.63, 2.15, 2.21, "lamp", 0)
    m.box(-0.10, 0.10, 0.52, 0.60, 2.17, 2.21, "red" if not police else "gold", 0)
    m.sym(0.48, 0.70, 0.36, 0.43, 2.14, 2.20, "orange", 0)


h = model("HORIZON")
coupe(h, PAINT, "white")
h.sym(0.60, 0.68, 0.90, 1.16, -2.04, -1.92, PAINT, 0.02)
h.box(-0.84, 0.84, 1.14, 1.21, -2.20, -1.86, PAINT, 0.03)
h.sym(0.82, 0.87, 1.04, 1.26, -2.22, -1.84, "white", 0.02)
h.box(-0.24, 0.24, 0.80, 0.86, 0.95, 1.45, "black", 0.015, top=(0.03, 0.02, 0.10))  # bonnet scoop

p = model("POLICE")
coupe(p, "white", "police")
p.box(-0.50, 0.50, 1.345, 1.40, -0.50, -0.24, "dark", 0.02)
p.box(-0.50, -0.06, 1.40, 1.54, -0.48, -0.26, "red", 0.02)
p.box(0.06, 0.50, 1.40, 1.54, -0.48, -0.26, "red", 0.02)

# --- Traffic --------------------------------------------------------------------------
t = model("SEDAN")  # low round-ish commuter, jump over it
rg = lambda w, yb, ym, yt: [(w - 0.06, yb), (w, ym), (w - 0.09, yt)]
t.loft([(-2.0, rg(0.76, 0.34, 0.55, 0.78)), (-1.85, rg(0.82, 0.24, 0.55, 0.86)), (0.8, rg(0.82, 0.24, 0.55, 0.82)),
        (1.8, rg(0.80, 0.26, 0.52, 0.70)), (2.0, rg(0.72, 0.32, 0.50, 0.62))], PAINT)
t.loft([(-1.50, [(0.68, 0.84), (0.66, 0.86)]), (-1.0, [(0.71, 0.84), (0.57, 1.22)]),
        (0.20, [(0.71, 0.82), (0.57, 1.23)]), (0.95, [(0.68, 0.80), (0.66, 0.82)])], "glass")
t.box(-0.60, 0.60, 1.21, 1.28, -1.06, 0.26, PAINT, top=(0.06, 0.06, 0.06))
t.sym(0.44, 0.74, 0.56, 0.74, -2.06, -1.90, "red", 0.015)
t.box(-0.20, 0.20, 0.50, 0.66, -2.06, -1.95, "white", 0)
t.box(-0.78, 0.78, 0.28, 0.42, -2.08, -1.90, "grey", 0.02)
t.sym(0.44, 0.70, 0.52, 0.64, 1.92, 2.03, "lamp", 0)
t.wheels(0.76, (-1.22, 1.22), 0.29, hub="grey")

TL = 6.0  # half length of both trucks


def cab(m, z0, z1, top, mat):
    m.box(-1.15, 1.15, 0.55, top, z0, z1, mat, 0.05, top=(0.08, 0.0, 0.22))
    m.box(-1.02, 1.02, top * 0.56, top * 0.86, z1 - 0.20, z1 + 0.0, "glass", 0)
    m.sym(0.55, 1.0, 0.72, 0.95, z1 - 0.04, z1 + 0.05, "lamp", 0.02)
    for s in (-1, 1):
        x = s * 1.11
        m.box(x - 0.06, x + 0.06, top * 0.56, top * 0.82, z0 + 0.35, z1 - 0.40, "glass", 0)


tr = model("TRUCK")  # tall box truck: avoid, or ride on the roof (3.2 m)
tr.box(-1.05, 1.05, 0.55, 0.80, -TL, TL - 0.6, "dark", 0.03)
tr.box(-1.22, 1.22, 0.80, 3.20, -TL, TL - 2.2, "white", 0.05)
tr.box(-1.25, 1.25, 1.55, 2.15, -TL + 0.10, TL - 2.3, PAINT, 0)
tr.box(-1.08, 1.08, 0.95, 3.06, -TL - 0.04, -TL + 0.05, PAINT, 0.02)  # rear doors
tr.box(-0.03, 0.03, 0.95, 3.06, -TL - 0.07, -TL, "black", 0)
tr.sym(0.10, 0.16, 1.1, 2.9, -TL - 0.09, -TL, "chrome", 0)
tr.cyl("z", 0, 2.25, -TL - 0.06, 0.52, 0.03, "white", 16, ink=0)      # rising-sun style fake logo
tr.cyl("z", 0, 2.25, -TL - 0.09, 0.32, 0.03, "red", 14, ink=0)
tr.sym(0.70, 1.10, 0.58, 0.76, -TL - 0.05, -TL + 0.05, "red", 0.015)
tr.sym(0.45, 0.66, 0.58, 0.76, -TL - 0.05, -TL + 0.05, "orange", 0)
cab(tr, TL - 2.1, TL, 2.75, PAINT)
tr.wheels(1.02, (-4.5, -3.4, 4.6), 0.48, 0.16, "grey", arch=False, n=10)

RAMP_LEN = 7.0
ra = model("RAMP")  # car carrier: 7 m ramp up to a 3 m deck
z0, z1, H = -TL, -TL + RAMP_LEN, 3.0
pts = [(s * 1.2, y, z) for s in (-1, 1) for y, z in ((0.02, z0), (H - 0.16, z1), (H, z1), (0.14, z0))]
ra.part(pts, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "orange", 0.05)
for k in range(5):  # chevrons painted on the ramp: "drive here"
    for s in (-1, 1):
        f0, d = 0.10 + k * 0.18, 0.075
        q = lambda x, f, up: (x, 0.14 + (H - 0.14) * f + up, z0 + RAMP_LEN * f)
        a = [q(0, f0 + d, 0), q(0, f0 + d * 2, 0), q(s * 1.0, f0 + d, 0), q(s * 1.0, f0, 0)]
        b = [(x, y + 0.04, z) for x, y, z in a]
        ra.part(a + b, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], "yellow", 0)
ra.box(-1.2, 1.2, H - 0.16, H, z1, TL - 2.0, "orange", 0.05)
ra.box(-1.0, 1.0, 0.55, 0.85, -2.2, TL - 0.5, "dark", 0.03)
for z in (-0.6, 1.0, 3.4):
    ra.sym(0.95, 1.10, 0.8, H - 0.15 if z > 1 else 0.14 + (H - 0.14) * (z - z0) / RAMP_LEN - 0.2, z - 0.08, z + 0.08, "grey", 0.02)
cab(ra, TL - 1.9, TL, 2.70, "blue")
ra.sym(1.02, 1.20, 0.30, 0.52, z0 + 0.35, z0 + 0.62, "red", 0.015)
ra.wheels(1.02, (-1.6, -0.5, 4.7), 0.48, 0.16, "grey", arch=False, n=10)

pk = model("PICKUP")  # absurdly lifted pickup: flatten and pass under (0.85 m clearance)
pk.box(-1.18, 1.18, 0.95, 1.12, -2.35, 2.35, "dark", 0.03)
pk.box(-1.20, 1.20, 1.12, 1.62, -2.45, 2.45, PAINT, 0.045)
pk.box(-1.02, 1.02, 1.60, 1.66, -2.30, -0.45, "black", 0)
pk.sym(1.02, 1.20, 1.62, 1.82, -2.45, -0.40, PAINT, 0.03)
pk.box(-1.20, 1.20, 1.62, 1.82, -2.45, -2.30, PAINT, 0.03)
pk.box(-1.08, 1.08, 1.62, 2.25, -0.40, 1.15, "glass", 0.04, top=(0.14, 0.12, 0.45))
pk.box(-0.96, 0.96, 2.24, 2.32, -0.32, 0.74, PAINT, 0.03)
pk.box(-0.80, 0.80, 2.32, 2.44, -0.16, 0.00, "dark", 0.02)
for x in (-0.6, -0.2, 0.2, 0.6):
    pk.cyl("z", x, 2.50, -0.08, 0.12, 0.08, "yellow", 8, ink=0.02)
pk.sym(0.88, 1.16, 1.22, 1.54, -2.52, -2.40, "red", 0.015)
pk.box(-0.62, 0.62, 1.26, 1.50, -2.49, -2.40, "white", 0)
pk.sym(0.75, 1.10, 1.24, 1.50, 2.40, 2.50, "lamp", 0.015)
for y in (0.86, 0.90):  # hazard strip on the rear edge says "low bridge"
    pass
for k in range(8):
    pk.box(-1.2 + k * 0.3, -0.9 + k * 0.3, 0.88, 1.06, -2.50, -2.36, "yellow" if k % 2 else "black", 0)
pk.wheels(1.24, (-1.50, 1.50), 0.62, 0.20, "yellow", arch=False, n=12)

c = model("COIN")
c.cyl("z", 0, 0, 0, 0.42, 0.06, "gold", 14, ink=0.05)
c.cyl("z", 0, 0, 0, 0.30, 0.08, "yellow", 12, ink=0)
c.box(-0.09, 0.09, -0.09, 0.09, -0.10, 0.10, "orange", 0)  # square hole, like a 5-yen coin

# --- Scenery (Tokyo elevated expressway) -------------------------------------------------
def tower(name, w, h, d, wall, lit, crown):
    b = model(name)
    b.box(-w, w, -12, h, -d, d, wall, 0.12)
    rows, cols = int(h // 3), 4
    for r in range(rows):
        for k in range(cols):
            x = -w + w * 2 * (k + 0.5) / cols
            m_ = lit if (r * 7 + k * 5 + r * k) % 3 else "win2"
            b.box(x - w * 0.17, x + w * 0.17, 1 + r * 3, 2.7 + r * 3, -d - 0.06, -d + 0.02, m_, 0)
        for s in (-1, 1):
            b.box(s * w - 0.06, s * w + 0.06, 1 + r * 3, 2.7 + r * 3, -d * 0.75, d * 0.75, lit if r % 2 else "win2", 0)
    b.box(-w * 0.5, w * 0.5, h, h + 1.6, -d * 0.5, d * 0.5, "dark", 0.10)
    if crown:
        b.box(-w * 0.9, w * 0.9, h + 1.4, h + 5.0, -d * 0.7, -d * 0.7 + 0.5, crown, 0.14)
        b.box(-w * 0.72, w * 0.72, h + 2.8, h + 3.6, -d * 0.7 - 0.08, -d * 0.7, "white", 0)
    return b


tower("TOWER_A", 6, 24, 6, "wall2", "win", "magenta")
tower("TOWER_B", 5, 36, 5, "wall1", "win", None)
b = tower("TOWER_C", 7, 15, 5, "wall3", "win", "cyan")
for s in (-1, 1):  # vertical neon blades facing the road
    b.box(s * 7.0 - 0.3, s * 7.0 + 0.3, 3, 13, -5.9, -4.4, "magenta", 0.10)
    for k in range(4):
        b.box(s * 7.0 - 0.36, s * 7.0 + 0.36, 3.9 + k * 2.2, 5.2 + k * 2.2, -6.0, -4.7, "white", 0)

l = model("LAMP")  # stands on the right-hand rail, arm over the road (-x)
l.box(-0.09, 0.09, 0, 7.2, -0.09, 0.09, "grey", 0.03)
l.box(-2.0, 0.09, 7.1, 7.25, -0.07, 0.07, "grey", 0.03)
l.box(-2.5, -1.5, 6.98, 7.12, -0.16, 0.16, "lamp", 0.03)

s = model("SIGN")  # green expressway gantry
s.sym(7.0, 7.3, 0, 7.6, -0.15, 0.15, "grey", 0.04)
s.box(-7.3, 7.3, 7.3, 7.6, -0.12, 0.12, "grey", 0.04)
for x0, x1 in ((-5.6, -0.4), (0.4, 5.6)):
    s.box(x0, x1, 5.3, 8.2, -0.35, -0.15, "green", 0.06)
    s.box(x0 + 0.25, x1 - 0.25, 7.55, 7.95, -0.39, -0.3, "white", 0)
    s.box(x0 + 0.5, x0 + 3.0, 6.5, 7.1, -0.39, -0.3, "white", 0)
    s.box(x0 + 0.5, x0 + 2.2, 5.8, 6.2, -0.39, -0.3, "white", 0)
    a = [(x1 - 1.6, 6.0), (x1 - 0.5, 6.0), (x1 - 1.05, 7.0)]
    pts = [(x, y, -0.39) for x, y in a] + [(x, y, -0.30) for x, y in a]
    s.part(pts, [(0, 1, 2), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)], "yellow", 0)

k = model("SAKURA")
k.box(-0.22, 0.22, -3, 2.6, -0.22, 0.22, "trunk", 0.05)
for x, y, z, r in ((0, 4.0, 0, 1.9), (-1.2, 3.3, 0.3, 1.3), (1.3, 3.4, -0.2, 1.4)):
    k.cyl("y", x, y, z, r, r * 0.45, "pink", 8, ink=0.08, r2=r * 0.6)
    k.cyl("y", x, y - r * 0.75, z, r * 0.55, r * 0.30, "pink", 8, ink=0.08, r2=r)


# --- Export -------------------------------------------------------------------------------
def export():
    os.makedirs(GEN, exist_ok=True)
    with open(os.path.join(GEN, "meshes.h"), "w", newline="\n") as f:
        f.write("/* Generated by tools/build_models.py - do not edit. */\n#ifndef CR_MESHES_H\n#define CR_MESHES_H\n")
        f.write('#include "../core/types.h"\n\ntypedef enum {\n')
        f.write("".join(f"    SRC_{m.name},\n" for m in MODELS) + "    SRC_COUNT\n} SrcMesh;\n\n")
        f.write("extern const Mesh g_src_meshes[SRC_COUNT];\n#endif\n")
    with open(os.path.join(GEN, "meshes.c"), "w", newline="\n") as f:
        f.write('/* Generated by tools/build_models.py - do not edit. */\n#include "meshes.h"\n')
        for m in MODELS:
            assert len(m.v) < 65536
            f.write(f"\nstatic const Vtx v_{m.name}[] = {{\n")
            f.write("".join("{%gf,%gf,%gf,%d,%d,%d,%d},\n".replace("%gf", "%.4ff") % v for v in m.v))
            f.write(f"}};\nstatic const u16 i_{m.name}[] = {{\n")
            for a in range(0, len(m.i), 24):
                f.write(",".join(map(str, m.i[a:a + 24])) + ",\n")
            f.write("};\n")
        f.write("\nconst Mesh g_src_meshes[SRC_COUNT] = {\n")
        f.write("".join(f"    {{v_{m.name}, i_{m.name}, {len(m.v)}, {len(m.i)}}},\n" for m in MODELS) + "};\n")


def preview():
    """Renders the exported arrays themselves, so a winding or colour bug shows up here."""
    os.makedirs(PREVIEW, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    ids = {i.identifier for i in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items}
    try:
        sc.render.engine = "BLENDER_EEVEE"
    except TypeError:
        sc.render.engine = "BLENDER_EEVEE_NEXT"
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = 1200, 720
    w = bpy.data.worlds.new("w"); sc.world = w
    try:
        w.use_nodes = True
    except Exception:
        pass
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.95, 0.42, 0.30, 1)
    mat = bpy.data.materials.new("cel")
    mat.use_nodes = True
    mat.use_backface_culling = True
    nt = mat.node_tree
    nt.nodes.clear()
    at, em, ou = (nt.nodes.new(n) for n in ("ShaderNodeAttribute", "ShaderNodeEmission", "ShaderNodeOutputMaterial"))
    at.attribute_name = "Col"
    nt.links.new(at.outputs["Color"], em.inputs["Color"])
    nt.links.new(em.outputs[0], ou.inputs[0])
    paints = dict(HORIZON=(30, 110, 240), SEDAN=(255, 200, 40), TRUCK=(30, 170, 160), PICKUP=(230, 60, 60))
    obs = {}
    for m in MODELS:
        me = bpy.data.meshes.new(m.name)
        me.from_pydata([(v[0], v[2], v[1]) for v in m.v], [], [m.i[a:a + 3] for a in range(0, len(m.i), 3)])
        col = me.color_attributes.new("Col", "BYTE_COLOR", "POINT")
        for n, v in enumerate(m.v):
            rgb = tone(paints.get(m.name, (255, 255, 255)), v[6] - 250) if v[6] < 255 else v[3:6]
            col.data[n].color_srgb = [q / 255 for q in rgb] + [1]
        me.materials.append(mat)
        o = bpy.data.objects.new(m.name, me)
        sc.collection.objects.link(o)
        o.hide_render = True
        obs[m.name] = o
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    sc.collection.objects.link(cam)
    sc.camera = cam

    def shot(name, places, eye, target, lens=40):
        for o in obs.values():
            o.hide_render = True
        for n, (x, y) in places.items():
            obs[n].hide_render, obs[n].location = False, (x, y, 0)
        cam.data.lens = lens
        cam.data.clip_end = 1000
        cam.location = eye
        cam.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(PREVIEW, name + ".png")
        bpy.ops.render.render(write_still=True)

    sc.render.resolution_x = sc.render.resolution_y = 48  # 3DS home menu icon
    shot("icon", {"HORIZON": (0, 0)}, (-3.0, -5.2, 2.2), (0, -0.2, 0.68), 48)
    os.replace(os.path.join(PREVIEW, "icon.png"), os.path.join(ROOT, "src", "platform", "n3ds", "icon.png"))
    sc.render.resolution_x, sc.render.resolution_y = 1200, 720
    shot("horizon_rear", {"HORIZON": (0, 0)}, (-3.2, -5.6, 2.3), (0, -0.2, 0.62))
    shot("horizon_front", {"HORIZON": (0, 0)}, (3.6, 5.2, 1.7), (0, 0.1, 0.6))
    shot("traffic", {"TRUCK": (-8.0, 4), "RAMP": (-3.6, 3), "PICKUP": (0.6, 0), "SEDAN": (4.0, 0), "POLICE": (7.2, 0)},
         (-1, -15, 5.2), (-0.4, 0, 1.2), 32)
    shot("scenery", {"TOWER_A": (-24, 10), "TOWER_B": (-8, 16), "TOWER_C": (10, 8), "SAKURA": (22, 0), "LAMP": (28, 0),
                     "SIGN": (0, -10), "COIN": (0, -40)}, (0, -58, 12), (0, 0, 12), 30)


export()
print("MESHES", ", ".join(f"{m.name}:{len(m.i) // 3}t/{len(m.v)}v" for m in MODELS))
preview()
print("DONE")
