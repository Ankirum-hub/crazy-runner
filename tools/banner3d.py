# The 3D banner of the HOME menu: a night picture in relief, like a page of manga. From back to front: the sky, mount Fuji, Hinata, the cherry trees
# (art/banner_art.png, cut out by tools/art.py), then the real ANKI Horizon 31 of the game and the title, which come out of the frame.
#   blender --background --factory-startup --python-exit-code 1 --python tools/banner3d.py -- [logo.png] [--still]
# --still is what the game uses: nothing moves, and the HOME menu cannot turn the scene away from the player.
# Reads the car from src/gen/meshes.c. Output: build/banner3d_*.png (pictures) and build/banner3d.glb (model to convert).
# Everything is unlit: the light is painted into the vertex colours, so the HOME menu's own lamps do not matter.
import bpy, json, math, os, random, re, struct, sys
import numpy as np
from mathutils import Vector, Matrix

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
FLAGS, ARGS = [a for a in ARGS if a.startswith("--")], [a for a in ARGS if not a.startswith("--")]
OUT = os.path.join(ROOT, "build")
os.makedirs(OUT, exist_ok=True)
GREY, INK = (124, 122, 119), (14, 12, 30)
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o)
scene = bpy.context.scene


def lin(c):
    return tuple(((v / 255) / 12.92 if v / 255 <= .04045 else ((v / 255 + .055) / 1.055) ** 2.4) for v in c)


def material(name, image=None, alpha=False, cull=True):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    t = m.node_tree
    t.nodes.clear()
    out, em = t.nodes.new("ShaderNodeOutputMaterial"), t.nodes.new("ShaderNodeEmission")
    vc = t.nodes.new("ShaderNodeVertexColor")
    vc.layer_name = "Col"
    src = vc.outputs[0]
    if image:
        tx = t.nodes.new("ShaderNodeTexImage")
        tx.image = image
        mx = t.nodes.new("ShaderNodeMix")
        mx.data_type, mx.blend_type = "RGBA", "MULTIPLY"
        mx.inputs[0].default_value = 1
        t.links.new(src, mx.inputs[6]); t.links.new(tx.outputs[0], mx.inputs[7])
        src = mx.outputs[2]
    t.links.new(src, em.inputs[0])
    sh = em.outputs[0]
    if alpha and image:
        tr, ms = t.nodes.new("ShaderNodeBsdfTransparent"), t.nodes.new("ShaderNodeMixShader")
        t.links.new(tx.outputs[1], ms.inputs[0]); t.links.new(tr.outputs[0], ms.inputs[1]); t.links.new(sh, ms.inputs[2])
        sh = ms.outputs[0]
    t.links.new(sh, out.inputs[0])
    m.use_backface_culling = cull
    m.surface_render_method = "BLENDED" if name in ("glow", "title") else "DITHERED"
    return m


def mesh(name, pts, faces, cols, mat, uvs=None, parent=None):
    """cols: one sRGB colour per point"""
    me = bpy.data.meshes.new(name)
    me.from_pydata(pts, [], faces)
    a = me.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
    for k, c in enumerate(cols):
        a.data[k].color = lin(c) + (1,)
    if uvs:
        l = me.uv_layers.new(name="UV")
        for lp in me.loops:
            l.data[lp.index].uv = uvs[lp.vertex_index]
    me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    o.parent = parent
    return o


# ---- the car, straight from the game
SRC = open(os.path.join(ROOT, "src", "gen", "meshes.c")).read()


def load(name):
    v = re.search(r"Vtx v_%s\[\] = \{\n(.*?)\n\};" % name, SRC, re.S).group(1)
    v = [tuple(float(q.rstrip("f")) for q in l.strip("{},").split(",")) for l in v.split("\n")]
    i = re.search(r"u16 i_%s\[\] = \{\n(.*?)\n\};" % name, SRC, re.S).group(1)
    i = [int(q) for q in i.replace("\n", "").strip(",").split(",")]
    ni = int(re.search(r"\{v_%s, i_%s, \d+, (\d+)" % (name, name), SRC).group(1))
    return v, i[:ni], i[ni:]


cars = bpy.data.images.load(os.path.join(ROOT, "src", "gen", "cars.png"))
CAR, PLAIN = material("car", cars), material("plain")
LIGHT = Vector((-.45, .75, -.55)).normalized()  # game space, before the car is turned


def light(n, turn):
    d = (turn @ n).dot(LIGHT)
    return (1.52, 1.50, 1.56) if d > .72 else (1.10, 1.10, 1.24) if d > .30 else (.82, .78, 1.06) if d > -.15 else (.50, .45, .80)


def car_part(name, src, place, turn, parent, line=.022):
    v, body, ink = load(src)
    for part, ix in ((name, body), (name + "_ink", ink)):
        used = sorted(set(ix))
        at = {k: n for n, k in enumerate(used)}
        pts, cols, uvs = [], [], []
        for k in used:
            x, y, z, nx, ny, nz, nw, r, g, b, a, u, w = v[k]
            n = Vector((nx, ny, nz)) / 127
            p = Vector((x, y, z))
            if part != name:
                p += n * (nw / 62) * line
            p = place @ p
            pts.append((p.x, p.z, p.y))
            c = GREY if 250 <= a < 255 else (r, g, b)
            s = (1, 1, 1) if part != name or nw >= 3 else light((place.to_3x3() @ n).normalized(), turn)
            cols.append(tuple(min(255, q * f) for q, f in zip(c, s)))
            uvs.append((u / 2048, 1 - w / 2048))
        faces = [tuple(at[q] for q in ix[k:k + 3]) for k in range(0, len(ix), 3)]
        mesh(part, pts, [f for f in faces if len(set(f)) == 3], cols, CAR if part == name else PLAIN, uvs if part == name else None, parent)


YAW = math.radians(180 + 38)  # facing the player, three quarters
STEER = -.30
rig = bpy.data.objects.new("car_rig", None)
scene.collection.objects.link(rig)
turn = Matrix.Rotation(YAW, 3, "Y")
car_part("body", "HORIZON", Matrix.Identity(4), turn, rig)
for k in range(4):
    left, front = not k & 1, k & 2
    s = STEER if front else 0
    m = Matrix.Translation(((-1 if left else 1) * (.76 + .24 * abs(s)), .31, 1.32 if front else -1.30)) @ Matrix.Rotation(s + (math.pi if left else 0), 4, "Y")
    car_part("wheel%d" % k, "WHEEL", m, turn, rig)
rig.rotation_euler[2] = -YAW  # y and z are swapped in Blender, so the angle changes sign
rig.location = (.75, -.55, 0)
rig.scale = (1.16,) * 3


# ---- the piece of road, the moon, petals
def box(name, x0, x1, y0, y1, z0, z1, top, side, slant=0):
    p, c, f = [], [], []
    for q, col in (((4, 5, 6, 7), top), ((0, 1, 5, 4), side), ((1, 2, 6, 5), side), ((3, 0, 4, 7), side)):
        P = [(x0, y0, z0), (x1, y0, z0), (x1 + slant, y1, z0), (x0 + slant, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1 + slant, y1, z1), (x0 + slant, y1, z1)]
        f.append(tuple(range(len(p), len(p) + 4)))
        p += [P[k] for k in q]
        c += [col] * 4
    return mesh(name, p, f, c, PLAIN)


NIGHT = (18, 16, 85)
box("road", -3.3, 3.3, -2.6, 2.1, -.30, 0, (44, 38, 92), INK)
box("edge", -3.3, 3.3, -2.42, -2.28, 0, .012, (240, 238, 240), INK)
for k in range(4):
    box("dash%d" % k, -3.1 + 1.75 * k, -2.2 + 1.75 * k, 1.05, 1.17, 0, .012, (240, 238, 240), INK)
box("rail_ink", -3.34, 3.34, 1.40, 1.50, .28, .66, INK, INK)
box("rail", -3.3, 3.3, 1.36, 1.42, .33, .61, (232, 230, 242), (150, 146, 204))
for k in range(5):
    x = -2.9 + 1.45 * k
    box("post%d" % k, x - .06, x + .06, 1.44, 1.56, 0, .42, INK, INK)
    box("mark%d" % k, x - .07, x + .07, 1.32, 1.36, .40, .54, (255, 170, 60), (255, 170, 60))


def quad(name, x0, x1, y, z0, z1, mat, low, high=None, uv=(0, 0, 1, 1)):
    """upright, facing the player; uv in the picture, from its bottom left"""
    high = high or low
    return mesh(name, [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)], [(0, 1, 2, 3)], [low, low, high, high], mat,
                [(uv[0], uv[1]), (uv[2], uv[1]), (uv[2], uv[3]), (uv[0], uv[3])])


TOP = 3.98
ART_PNG, GLOW_PNG = os.path.join(ROOT, "art", "banner_art.png"), os.path.join(ROOT, "art", "banner_glow.png")
ART, GLOW = material("art", bpy.data.images.load(ART_PNG), True), material("glow", bpy.data.images.load(GLOW_PNG), True)
WHITE = (255, 255, 255)


def art(name, x0, x1, y, z0, z1, px, flip=False):
    """a piece of the sheet, px: left, top, right, bottom"""
    u0, v1, u1, v0 = px[0] / 256, 1 - px[1] / 256, px[2] / 256, 1 - px[3] / 256
    return quad(name, x0, x1, y, z0, z1, ART, WHITE, None, (u1, v0, u0, v1) if flip else (u0, v0, u1, v1))


quad("sky_low", -3.37, 3.37, 1.9, 0, .95, PLAIN, (120, 44, 128), NIGHT)
quad("sky", -3.37, 3.37, 1.9, .95, TOP + .07, PLAIN, NIGHT)
R = random.Random(5)
for k in range(26):
    x, z, r = R.uniform(-3.1, 3.1), R.uniform(2.2, TOP - .15), R.choice((.012, .018, .026))
    mesh("star%d" % k, [(x - r, 1.88, z), (x, 1.88, z - r), (x + r, 1.88, z), (x, 1.88, z + r)], [(0, 1, 2, 3)], [(226, 224, 255)] * 4, PLAIN)
art("fuji", -3.36, .02, 1.84, .42, 1.90, (0.5, 170.5, 149.5, 235.5))
art("hinata", -.62, 3.36, 1.72, TOP + .04 - 2.58, TOP + .04, (0.5, 0.5, 255.5, 165.5))
quad("bust", .3, 2.3, 1.74, .9, 1.62, PLAIN, NIGHT, (34, 32, 96))  # the drawing stops there, behind the car and the trees
for k, (x0, x1, y, z0, z1, flip) in enumerate(((.95, 3.36, 1.64, .55, 1.90, 0), (-.62, 1.40, 1.66, .42, 1.52, 0), (-3.36, -2.15, 1.62, .50, 1.20, 1))):
    art("tree%d" % k, x0, x1, y, z0, z1, (154.5, 170.5, 255.5, 223.5), flip)
T, PINK = .075, (255, 92, 128)  # the frame, in front of the edges of the drawing
for n, y, g, c in (("ink", 1.58, .05, INK), ("rim", 1.55, 0, PINK)):
    quad("frame_t_" + n, -3.3 - T - g, 3.3 + T + g, y, TOP - g, TOP + T + g, PLAIN, c if c is INK else (255, 176, 64))
    for q, x in (("l", -3.3 - T), ("r", 3.3)):
        quad("frame_%s_%s" % (q, n), x - g, x + T + g, y, 0, TOP + (0 if g else T), PLAIN, c, c if c is INK else (255, 176, 64))

for k, x in enumerate((-.56, .56)):  # the headlights
    bpy.context.view_layer.update()
    p = rig.matrix_world @ Vector((x, 2.10, .66))
    for n, w, h in (("a", .46, .46), ("b", 1.05, .13)):
        quad("glow%d%s" % (k, n), p.x - w, p.x + w, p.y - .16, p.z - h, p.z + h, GLOW, WHITE)


R = random.Random(11)
for k in range(12):  # cherry petals in front and behind: they show the depth
    x, y, z, a = R.uniform(-3.3, 3.3), R.uniform(-2.6, 1.6), R.uniform(.5, 3.2), R.uniform(0, 6.3)
    if y < 1.5 and z > 1.2:
        continue  # it would hide the title or the face
    q = [(.11, 0), (0, .06), (-.10, 0), (0, -.06)]
    mesh("petal%d" % k, [(x + u * math.cos(a) - w * math.sin(a), y, z + u * math.sin(a) + w * math.cos(a)) for u, w in q], [(0, 1, 2, 3)],
         [(255, 170, 204), (255, 208, 226), (255, 170, 204), (236, 130, 178)], material("petal%d" % k, cull=False))


# ---- the title: the picture given, or letters in relief until there is one
def word(s, x, y, z, size, col, side):
    for part, grow, depth, c in (("ink", .055, .13, INK), ("face", 0, .15, col)):
        cu = bpy.data.curves.new(s + part, "FONT")
        cu.font = bpy.data.fonts.load("C:/Windows/Fonts/ariblk.ttf", check_existing=True)
        cu.body, cu.size, cu.shear, cu.extrude, cu.offset, cu.resolution_u = s, size, .28, depth, grow, 2
        o = bpy.data.objects.new(s + part, cu)
        scene.collection.objects.link(o)
        o.location, o.rotation_euler = (x, y, z), (math.radians(90), 0, 0)
        bpy.context.view_layer.update()
        me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        mw = o.matrix_world.copy()
        bpy.data.objects.remove(o)
        pts, faces, cols = [], [], []
        for p in me.polygons:
            n = mw.to_3x3() @ p.normal
            if n.y > .5:
                continue  # never seen from behind
            faces.append(tuple(range(len(pts), len(pts) + len(p.vertices))))
            pts += [tuple(mw @ me.vertices[k].co) for k in p.vertices]
            cols += [c if n.y < -.5 or part == "ink" else side] * len(p.vertices)
        mesh(s + "_" + part, pts, faces, cols, PLAIN)


if ARGS:
    img = bpy.data.images.load(os.path.abspath(ARGS[0]))
    w = 3.75
    h = w * img.size[1] / img.size[0]
    x, y, z = -3.82, -.9, 1.92
    mesh("title", [(x, y, z), (x + w, y, z), (x + w, y, z + h), (x, y, z + h)], [(0, 1, 2, 3)], [(255, 255, 255)] * 4,
         material("title", img, True), [(0, 0), (1, 0), (1, 1), (0, 1)])
else:
    word("CRAZY", -3.15, -1.2, 2.45, 1.22, (255, 218, 50), (216, 120, 30))
    word("RUNNER", -3.35, -1.5, 1.58, 1.0, (250, 250, 255), (206, 40, 62))

# ---- into the space of the HOME menu: its camera is level, 44.786 away, so the scene is tilted a little
HOME = Matrix.Translation((0, 0, -4.9)) @ Matrix.Rotation(math.radians(9), 4, "X") @ Matrix.Scale(3.95, 4)
bpy.context.view_layer.update()
OBJ = [o for o in scene.objects if o.type == "MESH"]
for o in OBJ:
    m = HOME @ o.matrix_world
    o.data.transform(m)
for o in OBJ:
    o.parent, o.matrix_world = None, Matrix.Identity(4)
bpy.context.view_layer.update()
print("BANNER", sum(len(p.vertices) - 2 for o in OBJ for p in o.data.polygons), "triangles")

# ---- pictures through the camera of the HOME menu
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
scene.collection.objects.link(cam)
scene.camera = cam
cam.data.sensor_fit, cam.data.angle = "VERTICAL", .523599
cam.data.clip_start, cam.data.clip_end = 26.5, 1000
scene.render.engine = "BLENDER_EEVEE"
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 1200, 720
scene.world = bpy.data.worlds.new("w")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = lin((214, 220, 232)) + (1,)
for name, x in (("face", 0), ("left", -10), ("right", 10)):
    cam.location = (x, -44.786, 1)
    cam.rotation_euler = (Vector((0, 0, 1)) - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(OUT, "banner3d_%s.png" % name)
    bpy.ops.render.render(write_still=True)


# ---- the parts of the car's picture that are used, packed into 256 x 256
def pack(objs, W=256, H=128, scale=.72, pad=2):
    px = np.empty(1024 * 1024 * 4, dtype=np.float32)
    cars.pixels.foreach_get(px)
    px = px.reshape(1024, 1024, 4)  # bottom row first, like the v of Blender
    rects = set()
    for o in objs:
        uv = o.data.uv_layers[0].data
        for f in o.data.polygons:
            q = [uv[l].uv for l in f.loop_indices]
            r = [min(c[0] for c in q) * 1024, min(c[1] for c in q) * 1024, max(c[0] for c in q) * 1024, max(c[1] for c in q) * 1024]
            rects.add((math.floor(r[0]) - 1, math.floor(r[1]) - 1, math.ceil(r[2]) + 1, math.ceil(r[3]) + 1))
    rects = [list(r) for r in sorted(rects)]
    done = False
    while not done:  # join what overlaps
        done = True
        i = 0
        while i < len(rects):
            for j in range(len(rects) - 1, i, -1):
                a, b = rects[i], rects[j]
                if a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]:
                    rects[i] = [min(a[0], b[0]), min(a[1], b[1]), max(a[2], b[2]), max(a[3], b[3])]
                    del rects[j]
                    done = False
            i += 1
    while True:
        x = y = row = 0
        spot, ok = [], True
        for r in sorted(rects, key=lambda r: r[1] - r[3]):
            w, h = max(4, round((r[2] - r[0]) * scale)), max(4, round((r[3] - r[1]) * scale))
            if x + w + 2 * pad > W:
                x, y, row = 0, y + row, 0
            if w + 2 * pad > W or y + h + 2 * pad > H:
                ok = False
                break
            spot.append((r, x + pad, y + pad, w, h))
            x, row = x + w + 2 * pad, max(row, h + 2 * pad)
        if ok:
            break
        scale *= .97
    out = np.ones((H, W, 4), dtype=np.float32)
    for r, x, y, w, h in spot:
        for v in range(-pad, h + pad):
            for u in range(-pad, w + pad):
                x0 = r[0] + min(max(u, 0), w - 1) * (r[2] - r[0]) / w
                y0 = r[1] + min(max(v, 0), h - 1) * (r[3] - r[1]) / h
                x1, y1 = max(x0 + 1, x0 + (r[2] - r[0]) / w), max(y0 + 1, y0 + (r[3] - r[1]) / h)
                c = px[max(0, int(y0)):min(1024, math.ceil(y1)), max(0, int(x0)):min(1024, math.ceil(x1))].reshape(-1, 4)
                out[y + v, x + u, :3] = c[:, :3].mean(0)
    print("PICTURE", len(spot), "pieces at %.2f" % scale)
    im = bpy.data.images.new("bannercar", W, H, alpha=False)
    im.pixels.foreach_set(out.ravel())
    im.filepath_raw, im.file_format = os.path.join(OUT, "banner_car.png"), "PNG"
    im.save()

    def move(u, v):
        U, V = u * 1024, v * 1024
        for r, x, y, w, h in spot:
            if r[0] <= U <= r[2] and r[1] <= V <= r[3]:
                return (x + (U - r[0]) * w / (r[2] - r[0])) / W, (y + (V - r[1]) * h / (r[3] - r[1])) / H
        raise ValueError((U, V))
    return im.filepath_raw, move


CARS = [o for o in OBJ if o.data.materials[0] is CAR]
CAR_PNG, MOVE = pack(CARS)


# ---- the model for the converter: a small glTF file, one node per thing that moves
def srgb(c):
    return tuple(min(255, max(0, round(255 * (v * 12.92 if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055)))) for v in c[:3]) + (255,)


def node_of(o):
    n = o.name
    if n.startswith("petal"):
        return "petals%d" % (int(n[5:]) % 3)
    return "car" if n.startswith(("body", "wheel", "glow")) else "title" if n.startswith(("title", "CRAZY", "RUNNER")) else "place"


def export(path):
    blob, views, acc, meshes, nodes = bytearray(), [], [], [], []

    def add(data, kind, comp, count, lo=None, hi=None, target=None):
        while len(blob) % 4:
            blob.append(0)
        views.append(dict({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)}, **({"target": target} if target else {})))
        blob.extend(data)
        acc.append(dict({"bufferView": len(views) - 1, "componentType": comp, "count": count, "type": kind}, **({"min": lo, "max": hi} if lo else {})))
        if comp == 5121:
            acc[-1]["normalized"] = True
        return len(acc) - 1

    mats = [("car", CAR_PNG), ("plain", None), ("art", ART_PNG), ("glow", GLOW_PNG)] + ([("title", os.path.abspath(ARGS[0]))] if ARGS else [])
    groups = {}
    for o in OBJ:
        m = o.data.materials[0]
        k = {"car": 0, "art": 2, "glow": 3, "title": 4}.get(m.name, 1)
        groups.setdefault(node_of(o), {}).setdefault(k, []).append(o)
    total = 0
    for name, by in groups.items():
        every = [v.co for l in by.values() for o in l for v in o.data.vertices]
        mid = [(min(c[k] for c in every) + max(c[k] for c in every)) / 2 for k in range(3)]
        if "--still" in FLAGS:
            mid = [0, 0, 0]  # a node that always faces the player turns about its own centre: one common centre
        elif name == "car":
            mid[2] = min(c[2] for c in every)
        prims = []
        for k, l in sorted(by.items()):
            lut, ix, P, N, Q, T = {}, [], [], [], [], []
            for o in l:
                me = o.data
                col = me.color_attributes["Col"].data
                uv = me.uv_layers[0].data if me.uv_layers else None
                for f in me.polygons:
                    c = []
                    for li in f.loop_indices:
                        vi = me.loops[li].vertex_index
                        p, n = me.vertices[vi].co, f.normal
                        t = (0, 0)
                        if uv:
                            t = tuple(uv[li].uv)
                            t = MOVE(*t) if k == 0 else t
                        e = ((round(p.x - mid[0], 3), round(p.z - mid[2], 3), round(mid[1] - p.y, 3)), srgb(col[vi].color), (round(t[0], 4), round(t[1], 4)))
                        if e not in lut:
                            lut[e] = len(P)
                            P.append(e[0]); N.append((n.x, n.z, -n.y)); Q.append(e[1]); T.append((e[2][0], 1 - e[2][1]))
                        c.append(lut[e])
                    for q in range(1, len(c) - 1):
                        ix += [c[0], c[q], c[q + 1]]
                        if name.startswith("petals"):
                            ix += [c[0], c[q + 1], c[q]]
            assert len(P) < 65536
            total += len(P)
            at = {"POSITION": add(b"".join(struct.pack("<3f", *p) for p in P), "VEC3", 5126, len(P), [min(p[q] for p in P) for q in range(3)], [max(p[q] for p in P) for q in range(3)], 34962),
                  "NORMAL": add(b"".join(struct.pack("<3f", *p) for p in N), "VEC3", 5126, len(P), target=34962),
                  "COLOR_0": add(b"".join(bytes(q) for q in Q), "VEC4", 5121, len(P), target=34962)}
            if k != 1:
                at["TEXCOORD_0"] = add(b"".join(struct.pack("<2f", *t) for t in T), "VEC2", 5126, len(P), target=34962)
            prims.append({"attributes": at, "indices": add(struct.pack("<%dH" % len(ix), *ix), "SCALAR", 5123, len(ix), target=34963), "material": k})
        meshes.append({"name": name, "primitives": prims})
        nodes.append({"name": name, "mesh": len(meshes) - 1, "translation": [mid[0], mid[2], -mid[1]]})
    # slow, small movements that end where they began, 8 seconds
    chan, samp = [], []
    if "--still" not in FLAGS:
        STEPS = 32
        times = add(struct.pack("<%df" % (STEPS + 1), *[8 * k / STEPS for k in range(STEPS + 1)]), "SCALAR", 5126, STEPS + 1, [0], [8])
        for i, n in enumerate(nodes):
            if n["name"] == "place":
                continue
            x, y, z = n["translation"]
            ph = i * 1.3
            out = []
            for k in range(STEPS + 1):
                a = 2 * math.pi * (k % STEPS) / STEPS
                if n["name"] == "car":  # the engine: it shivers up and down, by very little
                    out.append((x, y + .07 * abs(math.sin(4 * a)), z))
                elif n["name"] == "title":
                    out.append((x, y + .25 * math.sin(a), z + .35 * math.cos(a)))
                else:
                    out.append((x + 1.5 * math.sin(a + ph), y + .9 * math.sin(2 * a + ph), z + .8 * math.cos(a + ph)))
            samp.append({"input": times, "output": add(b"".join(struct.pack("<3f", *q) for q in out), "VEC3", 5126, STEPS + 1), "interpolation": "LINEAR"})
            chan.append({"sampler": len(samp) - 1, "target": {"node": i, "path": "translation"}})
    images = []
    for name, png in mats:
        if png:
            d = open(png, "rb").read()
            while len(blob) % 4:
                blob.append(0)
            views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(d)})
            blob.extend(d)
            images.append((name, len(views) - 1))
    tex = {n: k for k, (n, _) in enumerate(images)}
    g = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": list(range(len(nodes)))}], "nodes": nodes, "meshes": meshes, "accessors": acc, "bufferViews": views,
         "images": [{"name": n, "mimeType": "image/png", "bufferView": v} for n, v in images], "samplers": [{"magFilter": 9729, "minFilter": 9729, "wrapS": 33071, "wrapT": 33071}],
         "textures": [{"source": k, "sampler": 0} for k in range(len(images))],
         "materials": [dict({"name": n, "pbrMetallicRoughness": dict({"baseColorFactor": [1, 1, 1, 1], "metallicFactor": 0, "roughnessFactor": 1},
                       **({"baseColorTexture": {"index": tex[n]}} if n in tex else {}))}, **({"alphaMode": "BLEND"} if n in ("title", "glow") else {"alphaMode": "MASK", "alphaCutoff": .5} if n == "art" else {})) for n, _ in mats]}
    if chan:
        g["animations"] = [{"name": "idle", "channels": chan, "samplers": samp}]
    while len(blob) % 4:
        blob.append(0)
    g["buffers"] = [{"byteLength": len(blob)}]
    j = json.dumps(g, separators=(",", ":")).encode()
    j += b" " * (-len(j) % 4)
    with open(path, "wb") as f:
        f.write(struct.pack("<4sII", b"glTF", 2, 28 + len(j) + len(blob)) + struct.pack("<I4s", len(j), b"JSON") + j + struct.pack("<I4s", len(blob), b"BIN\0") + blob)
    print("MODEL", total, "vertices", len(nodes), "nodes")


export(os.path.join(OUT, "banner3d.glb"))
print("DONE")
