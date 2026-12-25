# Crazy Runner - paints every texture, builds every 3D model and exports them for the game.
#
#   blender --background --factory-startup --python-exit-code 1 --python tools/build_models.py [-- notex] [nopreview]
#
# Output: src/gen/meshes.h, meshes.c, atlas_uv.h, *.png (see paint.py), docs/preview/*.png
#
# A vertex carries a normal, a colour and a place in the texture atlas. The cel shading is one
# picture (matcap.png) looked up with the normal, so it costs a console a single texture read.
# Ink outlines are an inside-out shell whose thickness the vertex shader sets from the distance.
#
# Game space: x right, y up, z forward, metres, origin on the ground at the model's centre.
import bpy, bmesh, math, os, sys, random
from mathutils import Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(ROOT, "src", "gen")
PREVIEW = os.path.join(ROOT, "docs", "preview")
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.dont_write_bytecode = True
import paint, driver, livery_parts
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []

PAINT = "PAINT"  # recoloured at load time by the game
MATTE, GLOSS, METAL, UNLIT = range(4)
C = dict(  # name: colour, shading
    white=((240, 240, 246), GLOSS), cream=((250, 232, 200), MATTE), black=((32, 30, 48), MATTE), tyre=((44, 42, 62), MATTE),
    grey=((138, 142, 166), MATTE), dark=((66, 66, 92), MATTE), chrome=((206, 212, 230), METAL), red=((255, 60, 52), UNLIT),
    orange=((255, 160, 56), UNLIT), yellow=((255, 206, 70), MATTE), gold=((255, 186, 24), GLOSS), blue=((40, 84, 190), GLOSS),
    green=((24, 130, 92), MATTE), trunk=((96, 66, 84), MATTE), lamp=((255, 240, 196), UNLIT), sodium=((255, 206, 124), UNLIT),
    police=((34, 36, 60), GLOSS), concrete=((122, 120, 150), MATTE), night=((36, 36, 70), UNLIT), night2=((62, 58, 96), UNLIT),
    jet=((32, 32, 42), GLOSS), cyan=((120, 214, 240), UNLIT), flap=((190, 44, 52), MATTE),
)
INK = (14, 12, 30)


class T:
    """A piece of the atlas laid flat on a face. axis x: seen from the side (a = z, b = y); z: from behind
    (a = x, b = y); y: from above (a = x, b = z). a0..a1 runs left to right, b0..b1 bottom to top."""
    def __init__(self, cell, axis, a0, a1, b0, b1, col=(255, 255, 255), cap=MATTE):
        self.cell, self.axis, self.r, self.col, self.cap = cell, axis, (a0, a1, b0, b1), col, cap

    def uv(self, p):
        a, b = {"x": (p[2], p[1]), "z": (p[0], p[1]), "y": (p[0], p[2])}[self.axis]
        a0, a1, b0, b1 = self.r
        s, t = min(1, max(0, (a - a0) / (a1 - a0))), min(1, max(0, (b - b0) / (b1 - b0)))
        u0, v0, u1, v1 = paint.UVS[PAGE][self.cell]
        return round(u0 + (u1 - u0) * s), round(v1 + (v0 - v1) * t)


def resolve(m, p):
    """material, position -> rgba, shading, uv"""
    if hasattr(m, "at"):  # a colour that depends on the place: hair of the driver
        return m.at(p) + (resolve("white", p)[2],)
    if isinstance(m, T):
        col = (200, 200, 200, 252) if m.col == PAINT else tuple(m.col) + (255,)
        return col, m.cap, m.uv(p)
    u0, v0, u1, v1 = paint.UVS[PAGE]["WHITE"]
    w = ((u0 + u1) // 2, (v0 + v1) // 2)
    return ((200, 200, 200, 252), GLOSS, w) if m == PAINT else (C[m][0] + (255,), C[m][1], w)


class Model:
    def __init__(self, name):
        self.name, self.v, self.i, self.o, self.lut, self.page = name, [], [], [], {}, PAGE
        self.art = [] if PAGE == "cars" else None  # painted faces, kept for a livery (livery_parts.py)
        self.rnd, self.flush = random.Random(name), ()  # flush: places along z where two parts meet without a line

    def vert(self, p, n, nw, rgba, uv):
        k = tuple(round(q, 4) for q in p) + tuple(round(q * 127) for q in n) + (int(nw),) + tuple(rgba) + tuple(uv)
        if k not in self.lut:
            self.lut[k] = len(self.v)
            self.v.append(k)
        return self.lut[k]

    def corner(self, p, n, m):
        rgba, cap, uv = resolve(m, p)
        return self.vert(p, (0, 0, 0) if cap == UNLIT else n, cap, rgba, uv)

    def panel(self, pts, mat, toward):
        """one flat polygon facing `toward`"""
        n = Vector()
        for k in range(1, len(pts) - 1):
            n += (Vector(pts[k]) - Vector(pts[0])).cross(Vector(pts[k + 1]) - Vector(pts[0]))
        n.normalize()
        if n.dot(Vector(toward)) < 0:
            n, pts = -n, list(reversed(pts))
        c = [self.corner(p, n, mat) for p in pts]
        if self.art is not None and isinstance(mat, T):
            livery_parts.take(self, mat.cell, n, [(p, n, mat.cap) for p in [pts[0]] + pts[:0:-1]])
        for k in range(1, len(c) - 1):
            self.i += [c[0], c[k + 1], c[k]]  # same winding as part(): x right, y up, z forward is left-handed

    def part(self, pts, faces, mats, ink=0.035, bevel=0.0, sharp=50):
        """pts in game space, closed polyhedron; mats: one material, one per face, or f(normal, centre)."""
        if FAR:
            bevel, ink = 0, ink if ink >= .03 else 0
            if max(max(p[k] for p in pts) - min(p[k] for p in pts) for k in range(3)) < .36:
                return  # less than two pixels at that distance
        bm = bmesh.new()
        vs = [bm.verts.new((p[0], p[2], p[1])) for p in pts]  # swap y/z for Blender
        for n, f in enumerate(faces):
            bf = bm.faces.new([vs[k] for k in f])
            bf.material_index = n
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.normal_update()
        g = lambda co: Vector((co[0], co[2], co[1]))
        if ink:
            uv = resolve("black", (0, 0, 0))[2]
            hull = {}
            for v in bm.verts:
                ns = []
                for f in v.link_faces:  # one vote per plane
                    if all(f.normal.dot(o) < 0.99 for o in ns):
                        ns.append(f.normal.copy())
                n = sum(ns, Vector())
                n = n.normalized() if n.length > 1e-6 else Vector((0, 0, 1))
                if any(abs(v.co.y - q) < .001 for q in self.flush):
                    n = Vector((n.x, 0, n.z)).normalized()
                far = 1 / max(0.55, min((n.dot(o) for o in ns), default=1))
                hull[v] = self.vert(g(v.co), g(n), min(127, 62 * far * self.rnd.uniform(0.72, 1.2)), INK + (255,), uv)
            for f in bm.faces:
                if any(all(abs(v.co.y - q) < .001 for v in f.verts) for q in self.flush):
                    continue
                c = [hull[v] for v in f.verts]
                for k in range(1, len(c) - 1):
                    self.o += [c[0], c[k + 1], c[k]]
        if bevel:
            es = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > math.radians(28)]
            bmesh.ops.bevel(bm, geom=es, offset=bevel, segments=1, affect="EDGES", clamp_overlap=True, material=-1)
            bm.normal_update()
        cs = math.cos(math.radians(sharp))
        for f in bm.faces:
            if f.calc_area() < 1e-7:
                continue
            m = mats
            if callable(mats):
                m = mats(g(f.normal), g(f.calc_center_median()))
            elif isinstance(mats, (list, tuple)):
                m = mats[f.material_index]
            c, kept = [], []
            for v in f.verts:
                n = Vector()
                for o in v.link_faces:
                    if o.normal.dot(f.normal) > cs:
                        n += o.normal * o.calc_area()
                n = n.normalized() if n.length > 1e-9 else f.normal
                c.append(self.corner(g(v.co), g(n), m))
                kept.append((g(v.co), g(n), MATTE if m == "black" else m.cap if isinstance(m, T) else GLOSS))
            if self.art is not None and (isinstance(m, T) or m == PAINT):
                livery_parts.take(self, m.cell if isinstance(m, T) else "PLAIN", g(f.normal), kept)
            for k in range(1, len(c) - 1):
                self.i += [c[0], c[k], c[k + 1]]
        bm.free()

    # --- shapes -----------------------------------------------------------------
    def box(self, x0, x1, y0, y1, z0, z1, mat, ink=0.035, top=(0, 0, 0), bevel=0.0):
        """top = (inset x, inset rear, inset front) applied to the upper face."""
        ix, ir, fr = top
        p = [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1),
             (x0 + ix, y1, z0 + ir), (x1 - ix, y1, z0 + ir), (x1 - ix, y1, z1 - fr), (x0 + ix, y1, z1 - fr)]
        self.part(p, BOX, mat, ink, bevel)

    def sym(self, x0, x1, *a, **k):
        self.box(x0, x1, *a, **k)
        self.box(-x1, -x0, *a, **k)

    def loft(self, stations, mat, ink=0.035, bevel=0.0):
        """stations: list of (z, [(x, y), ...]) with right-side points bottom to top; mirrored."""
        n = len(stations[0][1])
        pts, faces = [], []
        for z, ring in stations:
            pts += [(x, y, z) for x, y in ring] + [(-x, y, z) for x, y in reversed(ring)]
        r = 2 * n
        for s in range(len(stations) - 1):
            for k in range(r):
                a, b = s * r + k, s * r + (k + 1) % r
                faces.append((a, b, b + r, a + r))
        last = (len(stations) - 1) * r
        faces += [tuple(range(r)), tuple(last + k for k in range(r))]
        self.part(pts, faces, mat, ink, bevel)

    def cyl(self, axis, cx, cy, cz, r, half, mat, n=12, ink=0.03, side=None, r2=None, bevel=0.0):
        r2, n = r if r2 is None else r2, min(n, 8) if FAR else n
        pts = []
        for s, rad in ((-half, r), (half, r2)):
            for k in range(n):
                a = 2 * math.pi * (k + 0.5) / n
                u, w = rad * math.cos(a), rad * math.sin(a)
                pts.append({"x": (cx + s, cy + w, cz + u), "z": (cx + u, cy + w, cz + s),
                            "y": (cx + u, cy + s, cz + w)}[axis])
        faces = [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)]
        faces += [tuple(range(n)), tuple(range(n, 2 * n))]
        self.part(pts, faces, [side or mat] * n + [mat, mat], ink, bevel, 40)

    def tube(self, pts, r, mat, n=6, ink=0.03):
        """round bar through points; r: one radius or one per point"""
        rs, n = r if isinstance(r, (list, tuple)) else [r] * len(pts), 3 if FAR else n
        P = [Vector(p) for p in pts]
        ring, v = [], []
        for k, p in enumerate(P):
            d = (P[min(k + 1, len(P) - 1)] - P[max(k - 1, 0)]).normalized()
            a = d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))).normalized()
            b = d.cross(a)
            v += [tuple(p + (a * math.cos(q * 2 * math.pi / n) + b * math.sin(q * 2 * math.pi / n)) * rs[k]) for q in range(n)]
        f = [(s * n + q, s * n + (q + 1) % n, s * n + n + (q + 1) % n, s * n + n + q) for s in range(len(P) - 1) for q in range(n)]
        f += [tuple(range(n)), tuple(range(len(v) - n, len(v)))]
        self.part(v, f, mat, ink, 0, 65)

    def ball(self, cx, cy, cz, r, sy, mat, sub=2, ink=0.05, lumpy=0.0):
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=1 if FAR else sub, radius=1)
        bm.verts.ensure_lookup_table()
        k = [1 + self.rnd.uniform(-lumpy, lumpy) for _ in bm.verts]
        pts = [(cx + v.co.x * r * k[v.index], cy + v.co.z * r * sy * k[v.index], cz + v.co.y * r * k[v.index]) for v in bm.verts]
        faces = [tuple(v.index for v in f.verts) for f in bm.faces]
        bm.free()
        self.part(pts, faces, mat, ink, 0, 80)

    def wheel(self, x, y, z, r, w, face, s, n=14):
        t = T(face, "x", z - r, z + r, y - r, y + r)
        self.cyl("x", s * x, y, z, r, w, t, n, ink=0.02, side="tyre")

    def wheels(self, x, zs, r, w=0.12, face="WHEEL_STEEL", n=12):
        for z in zs:
            for s in (-1, 1):
                self.wheel(x, r, z, r, w, face, s, n)

    def arch(self, z, y, r0, r1, x0, x1, mat, n=9, well=True):
        """wheel arch flare on both sides, plus the dark hole behind the wheel"""
        if FAR:
            return
        for s in (-1, 1):
            if well:
                self.cyl("x", s * (x0 + 0.045), y, z, r0 + 0.02, 0.03, "black", 16, ink=0)
            pts = []
            for k in range(n + 1):
                a = math.pi * (k / n * 1.12 - 0.06)
                for r, x in ((r0, x0), (r1, x0), (r1 - 0.015, x1), (r0, x1)):
                    pts.append((s * x, max(0.2, y + r * math.sin(a)), z + r * math.cos(a)))
            f = [(k * 4 + q, k * 4 + (q + 1) % 4, k * 4 + 4 + (q + 1) % 4, k * 4 + 4 + q) for k in range(n) for q in range(4)]
            f += [(0, 1, 2, 3), tuple(n * 4 + q for q in range(4))]
            self.part(pts, f, mat, 0.02, 0, 40)

    def cabin(self, zr, zf, rr, rf, xb, xt, yb, yt, mat, side, roof=None, rear=(.08, .92, .10, .86), bevel=0.05):
        """painted greenhouse with window panes: zr..zf at the belt, rr..rf at the roof; side: [(s0, s1)] panes"""
        p = [(-xb, yb, zr), (xb, yb, zr), (xb, yb, zf), (-xb, yb, zf), (-xt, yt, rr), (xt, yt, rr), (xt, yt, rf), (-xt, yt, rf)]
        rt = T("ROOF", "y", -xt, xt, rr, rf, mat if isinstance(mat, str) and mat == PAINT else C[mat][0], GLOSS)
        self.part(p, BOX, lambda n, c: rt if n.y > .9 else mat, 0.03, bevel)

        def pane(q, box, t):
            a, b, c, d = (Vector(k) for k in q)
            f = lambda u, v: (a + (b - a) * u).lerp(d + (c - d) * u, v)
            n = (b - a).cross(d - a).normalized()
            mid = (a + b + c + d) / 4 - Vector((0, (yb + yt) / 2, (zr + zf) / 2))
            n = n if n.dot(mid) > 0 else -n
            u0, u1, v0, v1 = box
            self.panel([tuple(f(u, v) + n * 0.012) for u, v in ((u0, v0), (u1, v0), (u1, v1), (u0, v1))], t, n)
        pane((p[0], p[1], p[5], p[4]), rear, T("GLASS_REAR", "z", -xb, xb, yb, yt, cap=GLOSS))
        pane((p[3], p[2], p[6], p[7]), (.07, .93, .08, .88), T("GLASS_SIDE", "z", xb, -xb, yb, yt, cap=GLOSS))
        for k in ((1, 2, 6, 5), (0, 3, 7, 4)):
            for s0, s1 in side:
                pane([p[q] for q in k], (s0, s1, .12, .86), T("GLASS_SIDE", "x", zr, zf, yb, yt, cap=GLOSS))


BOX = [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
MODELS = []
PAGE = "atlas"  # the texture of the models being built: "cars" for the player's cars
FAR = False  # while True, the shapes below come out simpler: the version drawn far away


def model(name):
    m = Model(name + ("_FAR" if FAR else ""))
    m.rnd = random.Random(name)
    MODELS.append(m)
    return m


if "notex" in ARGS:  # same layout, old pictures: quicker while working on shapes
    import json
    for page, uv in json.load(open(os.path.join(ROOT, "build", "uv.json"))).items():
        paint.UVS[page].update({k: tuple(v) for k, v in uv.items()})
else:
    import json
    os.makedirs(GEN, exist_ok=True); os.makedirs(os.path.join(ROOT, "build"), exist_ok=True)
    paint.paint_all(GEN)
    json.dump(paint.UVS, open(os.path.join(ROOT, "build", "uv.json"), "w"))


def shell(m, st, cell, mat, top=None, lower=None):
    """car body from stations (z, half width, sill y, shoulder y, deck y); side art, plain top"""
    z0, z1 = st[0][0], st[-1][0]
    col = mat if mat == PAINT else C[mat][0]
    s = T(cell, "x", z0, z1, 0.18, 0.94, col, GLOSS)

    def pick(n, c):
        if abs(n.x) > .55:
            return s
        if top and n.y > .8 and top[0] < c.z < top[1]:
            return T("BONNET", "y", -.8, .8, top[0], top[1], col, GLOSS)
        return "black" if n.y < -.5 else mat
    m.loft([(z, [(w - .07, yb), (w - .005, yb + .09), (w + .012, .56), (w - .03, ys), (w - .11, yd)]) for z, w, yb, ys, yd in st], pick, 0.035, 0.022)


# --- ANKI Horizon 31 ---------------------------------------------------------------
# A caricature of the straight-edged Japanese coupes of 1987: long, low, flat bonnet, thick rear
# pillar, solid spoiler standing on the boot, four round lamps in a black louvred panel. Two-tone:
# the upper body takes the paint chosen by the player, the lower body and bumpers stay black. Every badge and word on it is invented.
def coupe(m, mat, side, police=False):
    W = 0.80
    low = "police" if police else "jet"
    two = T(side, "x", -2.24, 2.20, 0.18, 0.94, mat if mat == PAINT else C[mat][0], GLOSS)  # same two tones on the arches
    shell(m, [(-2.24, W - .05, .36, .80, .845), (-2.14, W - .01, .26, .85, .90), (-1.30, W, .22, .865, .915), (0.86, W, .21, .825, .875),
              (1.95, W - .015, .23, .755, .805), (2.20, W - .05, .30, .70, .745)], side, mat, top=(.86, 2.05))
    # low, long roof; short quarter window ahead of a thick pillar
    m.cabin(-1.52, 0.90, -0.84, 0.05, 0.70, 0.555, 0.88, 1.285, mat, [(.40, .93), (.235, .375)], rear=(.05, .95, .07, .90), bevel=.035)
    m.box(-0.80, 0.80, 0.42, 0.52, -2.37, -2.10, "black", 0.02, top=(.01, .02, 0), bevel=.02)                 # bumper: black strip
    m.box(-0.80, 0.80, 0.21, 0.43, -2.37, -2.10, low, 0.028, bevel=.03)
    m.box(-0.72, 0.72, 0.13, 0.23, -2.30, -2.05, low, 0.018, top=(-.05, -.04, 0))
    m.box(-0.81, 0.81, 0.23, 0.46, 2.02, 2.34, low, 0.028, top=(.03, 0, .04), bevel=.03)                      # front bumper
    m.box(-0.79, 0.79, 0.10, 0.23, 2.04, 2.38, low, 0.022, top=(0, 0, .04))                                   # chin blade
    for s in (-1, 1):  # bumpers wrap round to the wheels
        m.box(*sorted((s * .70, s * .812)), .23, .46, 1.74, 2.06, low, 0.02)
        m.box(*sorted((s * .70, s * .805)), .21, .43, -2.12, -1.72, low, 0.02)
        m.box(*sorted((s * .70, s * .805)), .43, .52, -2.12, -1.72, "black", 0.015)
    m.panel([(-.76, .115, 2.386), (.76, .115, 2.386), (.76, .45, 2.35), (-.76, .45, 2.35)], T("CHIN_COUPE", "z", .76, -.76, .115, .45), (0, 0, 1))
    m.sym(0.735, 0.825, 0.13, 0.27, -0.88, 0.90, low, 0.02, bevel=.02)                                        # sills
    for z in (-1.30, 1.32):
        m.arch(z, 0.31, 0.345, 0.405, 0.755, 0.845, two)
    for s in (-1, 1):  # square mirrors, side indicator
        m.box(*sorted((s * 0.72, s * 0.93)), 0.90, 1.03, 0.52, 0.66, "black", 0.018, bevel=.02)
        m.box(*sorted((s * 0.76, s * 0.91)), 0.915, 1.015, 0.505, 0.52, "cyan", 0)
        m.box(*sorted((s * 0.79, s * 0.822)), 0.60, 0.655, 1.78, 1.92, "orange", 0)
    y0, y1 = (.52, .83)
    m.panel([(-.745, y0, -2.262), (.745, y0, -2.262), (.745, y1, -2.262), (-.745, y1, -2.262)],
            T("REAR_POLICE" if police else "REAR_COUPE", "z", -.745, .745, y0, y1, cap=UNLIT), (0, 0, -1))
    m.panel([(-.735, .49, 2.225), (.735, .49, 2.225), (.735, .69, 2.225), (-.735, .69, 2.225)], T("NOSE_COUPE", "z", .735, -.735, .49, .69, cap=UNLIT), (0, 0, 1))
    for x in (-0.56, -0.42):
        m.cyl("z", x, 0.175, -2.36, 0.062, 0.09, "black", 10, ink=0.012, side="chrome")


# the cars the player drives, in their own file but with the names of this one
PAGE = "cars"
exec(compile(open(os.path.join(ROOT, "tools", "player_cars.py"), encoding="utf-8").read(), "player_cars.py", "exec"))
driver.build(model, T, C)
PAGE = "atlas"

p = model("POLICE")
coupe(p, "white", "SIDE_POLICE", True)
p.wheels(0.76, (-1.30, 1.32), 0.31)
p.box(-0.52, 0.52, 1.335, 1.385, -0.52, -0.22, "dark", 0.015)
p.sym(0.05, 0.52, 1.385, 1.52, -0.50, -0.24, "red", 0.02, top=(.03, .03, .03))
p.box(-0.05, 0.05, 1.385, 1.50, -0.48, -0.26, "chrome", 0)

def traffic():
    # --- Traffic --------------------------------------------------------------------------
    def saloon(name, rear, mat, side):
        t = model(name)
        shell(t, [(-2.0, .74, .32, .76, .82), (-1.88, .80, .24, .81, .865), (-1.2, .81, .22, .82, .87), (0.85, .81, .22, .79, .84),
                  (1.78, .79, .24, .68, .73), (1.99, .73, .30, .58, .64)], side, mat, top=(.85, 1.8))
        t.box(-.78, .78, .22, .40, -2.08, -1.9, "grey", .025, bevel=.03)
        t.box(-.78, .78, .22, .38, 1.86, 2.07, "grey", .025, bevel=.03)
        for z in (-1.22, 1.22):
            t.arch(z, .29, .325, .375, .755, .835, mat, 7)
        t.panel([(-.72, .43, -2.012), (.72, .43, -2.012), (.72, .74, -2.012), (-.72, .74, -2.012)], T(rear, "z", -.72, .72, .43, .74, cap=UNLIT), (0, 0, -1))
        t.panel([(-.68, .42, 2.0), (.68, .42, 2.0), (.68, .59, 2.0), (-.68, .59, 2.0)], T("FRONT", "z", .68, -.68, .42, .59, cap=UNLIT), (0, 0, 1))
        t.wheels(.76, (-1.22, 1.22), .29)
        return t


    t = saloon("SEDAN", "REAR_SEDAN", PAINT, "SIDE_SEDAN")  # low commuter, jump over it
    t.cabin(-1.52, .98, -1.0, .22, .72, .575, .85, 1.255, PAINT, [(.54, .93), (.10, .50)])
    t = saloon("TAXI", "REAR_TAXI", PAINT, "SIDE_SEDAN")
    t.cabin(-1.46, .96, -1.06, .24, .72, .59, .85, 1.255, PAINT, [(.54, .93), (.10, .50)])
    t.box(-.21, .21, 1.25, 1.42, -.46, -.26, T("TAXI", "z", -.21, .21, 1.25, 1.42, cap=UNLIT), .02, top=(.03, .02, .02))
    t = saloon("HATCH", "REAR_VAN", PAINT, "SIDE_VAN")
    t.cabin(-1.96, 1.0, -1.72, .20, .73, .61, .84, 1.27, PAINT, [(.62, .94), (.33, .59), (.06, .30)])
    t.box(-.55, .55, 1.24, 1.30, -1.98, -1.70, PAINT, .02, bevel=.015)

    TL = 6.0  # half length of both trucks


    def cab(m, z0, z1, top, mat):
        m.box(-1.15, 1.15, .50, top, z0, z1, mat, .045, top=(.08, 0, .24), bevel=.07)
        m.panel([(-1.0, top * .56, z1 - .11), (1.0, top * .56, z1 - .11), (.98, top * .87, z1 - .19), (-.98, top * .87, z1 - .19)], T("GLASS_SIDE", "z", 1, -1, top * .56, top * .87, cap=GLOSS), (0, 0, 1))
        m.panel([(-1.05, .62, z1 + .01), (1.05, .62, z1 + .01), (1.05, .98, z1 - .02), (-1.05, .98, z1 - .02)], T("FRONT", "z", 1.05, -1.05, .62, .98, cap=UNLIT), (0, 0, 1))
        m.box(-1.17, 1.17, .38, .60, z1 - .3, z1 + .08, "grey", .03, bevel=.04)
        for s in (-1, 1):
            z = (z0 + .30, z1 - .35)
            m.panel([(s * 1.128, top * .55, z[0]), (s * 1.128, top * .55, z[1]), (s * 1.095, top * .84, z[1] - .14), (s * 1.095, top * .84, z[0])],
                    T("GLASS_SIDE", "x", z[0], z[1], top * .55, top * .84, cap=GLOSS), (s, 0, 0))
            m.box(*sorted((s * 1.18, s * 1.34)), top * .58, top * .84, z1 - .30, z1 - .22, "black", .015)
        m.sym(.35, .47, top, top + .07, z1 - .5, z1 - .4, "orange", 0); m.box(-.06, .06, top, top + .07, z1 - .5, z1 - .4, "orange", 0)


    def readable(cell, z0, z1, y0, y1):
        """side picture whose text reads correctly from both sides"""
        return lambda n: T(cell, "x", *((z1, z0) if n.x < 0 else (z0, z1)), y0, y1)


    def truck(name, k):
        m = model(name)  # tall box truck: avoid, or ride on the roof (3.2 m)
        zf = TL - 2.2
        m.box(-.95, .95, .52, .80, -TL + .05, TL - .6, "dark", .02)
        sd, dr = readable("BOX_" + k, -TL, zf, .80, 3.20), T("DOOR_" + k, "z", -1.22, 1.22, .80, 3.20)
        rf = T("BOXROOF", "y", -1.22, 1.22, -TL, zf)
        m.box(-1.22, 1.22, .80, 3.20, -TL, zf, lambda n, c: sd(n) if abs(n.x) > .7 else dr if n.z < -.7 else rf if n.y > .7 else "grey", .05, bevel=.04)
        m.box(-1.20, 1.20, .52, .80, -TL - .06, -TL + .1, "dark", .025)
        m.panel([(-1.14, .54, -TL - .07), (1.14, .54, -TL - .07), (1.14, .78, -TL - .07), (-1.14, .78, -TL - .07)], T("TAIL_TRUCK", "z", -1.14, 1.14, .54, .78, cap=UNLIT), (0, 0, -1))
        m.sym(.72, 1.18, .12, .50, -TL + .55, -TL + .60, "flap", .015)
        for q in range(5):  # side marker lights
            z = -TL + .7 + q * 1.75
            m.sym(1.20, 1.25, .84, .93, z, z + .16, "orange", 0)
        m.sym(.92, 1.16, .38, .74, -1.7, .9, "chrome", .02, bevel=.05)                                      # tank
        m.sym(1.02, 1.08, .34, .70, -2.3, 3.2, "grey", 0)
        m.sym(.98, 1.12, 3.02, 3.12, -TL - .045, -TL, "red", 0)
        cab(m, TL - 2.1, TL, 2.75, PAINT)
        m.wheels(1.02, (-4.6, -3.5, 4.6), .48, .17, "WHEEL_TRUCK")


    for q in "ABC":
        truck("TRUCK_" + q, q)

    RAMP_LEN = 7.0
    ra = model("RAMP")  # car carrier: 7 m ramp up to a 3 m deck
    z0, z1, H = -TL, -TL + RAMP_LEN, 3.0
    pts = [(s * 1.2, y, z) for s in (-1, 1) for y, z in ((0.02, z0), (H - 0.16, z1), (H, z1), (0.14, z0))]
    rt = T("RAMP", "y", -1.2, 1.2, z0, TL - 2.0, cap=UNLIT, col=(236, 228, 236))
    ra.part(pts, [(0, 1, 2, 3), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], lambda n, c: rt if n.y > .5 else "grey", .05)
    ra.box(-1.2, 1.2, H - .16, H, z1, TL - 2.0, lambda n, c: rt if n.y > .5 else "grey", .05)
    for s in (-1, 1):  # side rails with lamps: the way up is visible from afar
        ra.tube([(s * 1.24, .22, z0 + .1), (s * 1.24, H + .06, z1), (s * 1.24, H + .06, TL - 2.0)], .055, "yellow", 5, .02)
        for q in range(6):
            f = .06 + q * .175
            ra.box(s * 1.24 - .05, s * 1.24 + .05, .24 + (H - .14) * f, .34 + (H - .14) * f, z0 + RAMP_LEN * f - .05, z0 + RAMP_LEN * f + .05, "sodium", 0)
    ra.box(-.95, .95, .52, .85, -2.2, TL - .5, "dark", .02)
    for z in (-.6, 1.0, 3.4):
        ra.sym(.95, 1.10, .8, H - .15 if z > 1 else .14 + (H - .14) * (z - z0) / RAMP_LEN - .2, z - .08, z + .08, "grey", .02)
    cab(ra, TL - 1.9, TL, 2.70, "blue")
    ra.sym(1.02, 1.22, .30, .52, z0 + .30, z0 + .62, "red", .015)
    ra.wheels(1.02, (-1.6, -.5, 4.7), .48, .17, "WHEEL_TRUCK")

    pk = model("PICKUP")  # absurdly lifted pickup: flatten and pass under (0.88 m clearance)
    pk.box(-1.10, 1.10, .96, 1.14, -2.35, 2.35, "dark", .02)
    pk.box(-1.20, 1.20, 1.12, 1.66, -2.45, 2.45, lambda n, c: T("REAR_PICKUP", "z", -1.2, 1.2, 1.12, 1.66, PAINT, GLOSS) if n.z < -.8 else PAINT, .04, bevel=.06)
    for s in (-1, 1):  # lit lamps over the painted panel
        pk.panel([(s * 1.17, 1.16, -2.462), (s * .90, 1.16, -2.462), (s * .90, 1.62, -2.462), (s * 1.17, 1.62, -2.462)], T("REAR_PICKUP", "z", -1.2, 1.2, 1.12, 1.66, cap=UNLIT), (0, 0, -1))
    pk.panel([(-1.0, 1.70, -2.28), (1.0, 1.70, -2.28), (1.0, 1.70, -.42), (-1.0, 1.70, -.42)], "black", (0, 1, 0))
    pk.sym(1.0, 1.20, 1.64, 1.84, -2.45, -.40, PAINT, .025, bevel=.03)
    pk.box(-1.20, 1.20, 1.64, 1.84, -2.45, -2.30, PAINT, .025, bevel=.03)
    pk.cabin(-.42, 1.30, -.30, .72, 1.08, .92, 1.64, 2.33, PAINT, [(.10, .86)])
    pk.tube([(-1.0, 1.7, -.62), (-.92, 2.44, -.62), (.92, 2.44, -.62), (1.0, 1.7, -.62)], .055, "chrome", 6, .02)
    for x in (-.6, -.2, .2, .6):
        pk.cyl("z", x, 2.56, -.62, .12, .07, "lamp", 10, ink=.02, side="black")
    pk.panel([(-1.1, 1.2, 2.462), (1.1, 1.2, 2.462), (1.1, 1.5, 2.462), (-1.1, 1.5, 2.462)], T("FRONT", "z", 1.1, -1.1, 1.2, 1.5, cap=UNLIT), (0, 0, 1))
    pk.box(-1.2, 1.2, .89, 1.07, -2.52, -2.36, T("HAZARD", "z", -1.2, 1.2, .89, 1.07, cap=UNLIT), .02)
    pk.wheels(1.24, (-1.50, 1.50), .62, .20, "WHEEL_TRUCK", 16)
    for z in (-1.5, 1.5):
        pk.sym(1.0, 1.42, 1.28, 1.36, z - .5, z + .5, "black", .015, bevel=.03)

    c = model("COIN")  # like a 5-yen coin
    c.cyl("z", 0, 0, 0, .42, .06, T("COIN", "z", -.42, .42, -.42, .42, cap=UNLIT), 18, ink=.04, side="gold")


def roadside():
    l = model("LAMP")  # stands on the right-hand rail, arm over the road (-x)
    l.tube([(0, 0, 0), (0, 5.6, 0), (-.25, 6.7, 0), (-.95, 7.25, 0), (-2.0, 7.35, 0)], [.10, .08, .07, .06, .05], "grey", 6, .025)
    l.box(-2.7, -1.75, 7.22, 7.40, -.17, .17, lambda n, c: "sodium" if n.y < -.5 else "grey", .025, top=(.1, .05, .05))
    l.box(-.16, .16, -.1, .25, -.16, .16, "dark", .02)

    k = model("SAKURA")
    k.tube([(0, -3, 0), (.12, 0, 0), (-.10, 1.5, .1), (.10, 2.9, 0)], [.36, .27, .22, .16], "trunk", 6, .04)
    if not FAR:
        k.tube([(-.05, 1.6, .1), (-.9, 2.6, .2), (-1.5, 3.5, .3)], [.14, .10, .06], "trunk", 5, .03)
        k.tube([(0, 1.9, 0), (.9, 2.8, -.2), (1.5, 3.4, -.3)], [.13, .09, .05], "trunk", 5, .03)
    for x, y, z, r in ((0, 4.6, 0, 1.75), (-1.5, 3.8, .3, 1.35), (1.6, 3.8, -.2, 1.4), (.3, 3.5, -.9, 1.2)):
        bl = T("BLOSSOM", "z", x - r, x + r, y - r, y + r) if FAR else lambda n, c, r=r, y=y: T("BLOSSOM", "z", x - r, x + r, y - r, y + r) if abs(n.z) > .5 else T("BLOSSOM", "x", z - r, z + r, y - r, y + r) if abs(n.x) > .5 else T("BLOSSOM", "y", x - r, x + r, z - r, z + r)
        k.ball(x, y, z, r, .78, bl, 2, .07, .10)
    for x, y, z, r in ((-2.6, 3.7, -.2, .9), (2.75, 3.6, -.3, .9), (-1.3, 5.2, -.3, .9), (1.2, 5.5, -.2, .9), (-.7, 2.7, -1.4, .8), (1.5, 2.8, -1.1, .8)):
        for tw in ((0, 0, -1), (0, 0, 1)):
            k.panel([(x - r, y - r, z), (x + r, y - r, z), (x + r, y + r, z), (x - r, y + r, z)], T("LEAVES", "z", x - r, x + r, y - r, y + r, (236, 228, 240)), tw)


for FAR in (False, True):
    traffic()
    roadside()
FAR = False

# --- Scenery (Tokyo elevated expressway) -------------------------------------------------
SIDE, FRONT_, BACK_ = (255, 250, 255), (206, 200, 232), (120, 116, 160)


def tower(name, w, h, d, cell, rep=(1, 1), base=-7):
    """rep: how many copies of the picture across the front and the sides"""
    b = model(name)
    for s, col in ((-1, FRONT_), (1, BACK_)):
        for k in range(rep[0]):
            x0, x1 = -w + 2 * w * k / rep[0], -w + 2 * w * (k + 1) / rep[0]
            b.panel([(x0, base, s * d), (x1, base, s * d), (x1, h, s * d), (x0, h, s * d)], T(cell, "z", x0, x1, base, h, col, UNLIT), (0, 0, s))
    for s in (-1, 1):
        for k in range(rep[1]):
            q0, q1 = -d + 2 * d * k / rep[1], -d + 2 * d * (k + 1) / rep[1]
            b.panel([(s * w, base, q0), (s * w, base, q1), (s * w, h, q1), (s * w, h, q0)], T(cell, "x", q0, q1, base, h, SIDE, UNLIT), (s, 0, 0))
    b.box(-w - .15, w + .15, h, h + .5, -d - .15, d + .15, "night2", 0)
    return b


def blade(b, cell, w, d, y0, y1, z=0.0):
    """vertical shop sign standing out from both sides, readable from the road"""
    for s in (-1, 1):
        x0, x1 = sorted((s * (w + .15), s * (w + 1.75)))
        b.box(x0, x1, y0, y1, -d + z, -d + z + .35, lambda n, c: T(cell, "z", x0, x1, y0, y1, cap=UNLIT) if n.z < -.5 else "night2", .06)


def advert(b, cell, w, y, d, h=4.4):
    b.box(-w, w, y, y + h, -d, -d + .4, lambda n, c: T(cell, "z", -w, w, y, y + h, cap=UNLIT) if n.z < -.5 else "night2", .08)
    for x in (-w * .6, w * .6):
        b.tube([(x, y - 1.2, -d + .5), (x, y + h * .6, -d + .5), (x, y - 1.2, -d + 2.4)], .10, "night", 4, 0)


a = tower("TOWER_A", 6, 26, 6, "FAC_A")
a.box(-3, 3, 26.5, 28, -2, 4, "night", 0); advert(a, "AD_A", 5.2, 27.4, 5.4, 5.2)
b = tower("TOWER_B", 7.5, 31, 5, "FAC_B")
b.box(-2, 2, 31.5, 34, -1.5, 2, "night", 0); b.cyl("y", 4.4, 33.4, 0, 1.3, 1.2, "night2", 8, ink=.06)
c = tower("TOWER_C", 5.5, 46, 5.5, "FAC_C")
c.box(-3.4, 3.4, 46.5, 49, -3.4, 3.4, "night", 0); c.tube([(0, 49, 0), (0, 56, 0)], .12, "night2", 4, 0)
for x, y, z in ((0, 56, 0), (-5.4, 46.7, -5.4), (5.4, 46.7, -5.4)):
    c.box(x - .22, x + .22, y, y + .44, z - .22, z + .22, "red", 0)
d = tower("TOWER_D", 3.9, 20, 5.5, "FAC_D")
blade(d, "SGN_A", 3.9, 5.5, 10.6, 16.6); blade(d, "SGN_D", 3.9, 5.5, 4.0, 9.8, 1.6); d.box(-1.5, 1.5, 20.5, 22.4, -1, 2, "night", 0)
e = tower("TOWER_E", 5, 28, 5, "FAC_E")
blade(e, "SGN_B", 5, 5, 14, 22); advert(e, "AD_C", 4.6, 29.6, 4.6, 4.6)
f = tower("TOWER_F", 7.5, 15, 7, "FAC_F")
advert(f, "AD_B", 5.6, 16.6, 6.2, 5.6); blade(f, "SGN_F", 7.5, 7, 6, 12)

def gantry(name, boards):
    s = model(name)  # high enough to stay out of sight lines from a truck roof
    for q in (-1, 1):
        s.tube([(q * 7.95, 0, 0), (q * 7.95, 14.0, 0)], .17, "grey", 6, .04)
    for y in (12.0, 13.6):
        s.tube([(-7.95, y, 0), (7.95, y, 0)], .09, "grey", 4, .03)
    for k in range(13):
        x = -7.4 + k * 1.23
        s.tube([(x, 12.0 if k % 2 else 13.6, 0), (x + 1.23, 13.6 if k % 2 else 12.0, 0)], .05, "grey", 3, 0)
    for cell, x0, x1, y0, y1 in boards:
        s.box(x0, x1, y0, y1, -.42, -.2, lambda n, c: T(cell, "z", x0, x1, y0, y1, cap=UNLIT) if n.z < -.5 else "dark", .05)


gantry("SIGN", [("ROAD_A", -5.9, -.4, 11.2, 14.2), ("ROAD_B", .4, 5.9, 11.2, 14.2)])
gantry("SIGN2", [("MATRIX", -5.4, 5.4, 11.4, 13.65)])

o = model("OVERPASS")  # another line crossing above
for s in (-1, 1):
    for k in range(6):
        x0, x1 = -42 + k * 14, -28 + k * 14
        o.panel([(x0, 14.0, s * 4), (x1, 14.0, s * 4), (x1, 16.6, s * 4), (x0, 16.6, s * 4)], T("GIRDER", "z", x0, x1, 14.0, 16.6), (0, 0, s))
o.panel([(-42, 14.0, -4), (42, 14.0, -4), (42, 14.0, 4), (-42, 14.0, 4)], "night", (0, -1, 0))
for x in (-10.4, 18.6):
    o.box(x - .9, x + .9, -8, 13.0, -1.2, 1.2, "concrete", .06, bevel=.12)
    o.box(x - 2.4, x + 2.4, 12.8, 14.0, -1.6, 1.6, "concrete", .06, bevel=.1)
for k in range(9):
    o.box(-32.3 + k * 8, -31.7 + k * 8, 13.82, 14.0, -.8, .8, "sodium", 0)

# --- Export -------------------------------------------------------------------------------
def reorder(ix, size=16):
    """Same triangles in an order that reuses the vertices the graphics chip has just computed (it remembers 16)."""
    tris = [tuple(ix[k:k + 3]) for k in range(0, len(ix), 3)]
    users = {}
    for t, tri in enumerate(tris):
        for v in tri:
            users.setdefault(v, set()).add(t)
    left, cache, out, start = set(range(len(tris))), [], [], 0
    while left:
        near = {t for v in cache for t in users[v]}
        if near:  # fewest new vertices, then the one that finishes off old vertices
            best = min(near, key=lambda t: (sum(v not in cache for v in tris[t]), sum(len(users[v]) for v in tris[t]), t))
        else:
            while start not in left:
                start += 1
            best = start
        left.discard(best)
        for v in tris[best]:
            users[v].discard(best)
            if v not in cache:
                cache = (cache + [v])[-size:]
        out += tris[best]
    return out


def export():
    os.makedirs(GEN, exist_ok=True)
    with open(os.path.join(GEN, "atlas_uv.h"), "w", newline="\n") as f:
        f.write("/* Generated by tools/build_models.py - do not edit. Places in the atlas: u0, v0, u1, v1 in 1/2048. */\n#ifndef CR_ATLAS_UV_H\n#define CR_ATLAS_UV_H\n")
        f.write("".join("#define UV_%s %d, %d, %d, %d\n" % ((n,) + v) for n, v in sorted(paint.UV.items())))
        f.write("#define UV_WHITE_U0 %d\n#define UV_WHITE_V0 %d\n#define UV_WHITE_U1 %d\n#define UV_WHITE_V1 %d\n#endif\n" % paint.UV["WHITE"])
    with open(os.path.join(GEN, "meshes.h"), "w", newline="\n") as f:
        f.write("/* Generated by tools/build_models.py - do not edit. */\n#ifndef CR_MESHES_H\n#define CR_MESHES_H\n")
        f.write('#include "../core/types.h"\n\ntypedef enum {\n')
        f.write("".join(f"    SRC_{m.name},\n" for m in MODELS) + "    SRC_COUNT\n} SrcMesh;\n\n")
        f.write("extern const Mesh g_src_meshes[SRC_COUNT];\n#endif\n")
    with open(os.path.join(GEN, "meshes.c"), "w", newline="\n") as f:
        f.write('/* Generated by tools/build_models.py - do not edit. */\n#include "meshes.h"\n')
        for m in MODELS:
            assert len(m.v) < 65536
            m.i, m.o = reorder(m.i), reorder(m.o)
            f.write(f"\nstatic const Vtx v_{m.name}[] = {{\n")
            f.write("".join("{%.4ff,%.4ff,%.4ff,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d},\n" % v for v in m.v))
            f.write(f"}};\nstatic const u16 i_{m.name}[] = {{\n")
            for a in range(0, len(m.i + m.o), 24):
                f.write(",".join(map(str, (m.i + m.o)[a:a + 24])) + ",\n")
            f.write("};\n")
        f.write("\nconst Mesh g_src_meshes[SRC_COUNT] = {\n")
        f.write("".join(f"    {{v_{m.name}, i_{m.name}, {len(m.v)}, {len(m.i)}, {len(m.o)}, {int(m.page == 'cars')}}},\n" for m in MODELS) + "};\n")


for m in [m for m in MODELS if m.art]:
    livery_parts.build(m, model(m.name + "_ART"))
export()
print("MESHES", ", ".join(f"{m.name}:{len(m.i) // 3}+{len(m.o) // 3}t/{len(m.v)}v" for m in MODELS))
print("DONE")
