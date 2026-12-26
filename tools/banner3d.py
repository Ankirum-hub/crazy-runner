# The 3D banner of the HOME menu: the ANKI Horizon 31 on a piece of night road, the moon and the title.
#   blender --background --factory-startup --python-exit-code 1 --python tools/banner3d.py -- [logo.png]
# Reads the car from src/gen/meshes.c. Output: build/banner3d_*.png (pictures) and build/banner3d.glb (model to convert).
# Everything is unlit: the light is painted into the vertex colours, so the HOME menu's own lamps do not matter.
import bpy, math, os, re, sys, random
from mathutils import Vector, Matrix

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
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
    return (1.42, 1.38, 1.34) if d > .72 else (1.12, 1.10, 1.10) if d > .30 else (.88, .87, .98) if d > -.15 else (.58, .56, .78)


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
rig.location = (.95, -.15, 0)
rig.scale = (1.22,) * 3


# ---- the piece of road, the moon, petals
def box(name, x0, x1, y0, y1, z0, z1, top, side, slant=0):
    p, c, f = [], [], []
    for q, col in (((4, 5, 6, 7), top), ((0, 1, 5, 4), side), ((1, 2, 6, 5), side), ((3, 0, 4, 7), side)):
        P = [(x0, y0, z0), (x1, y0, z0), (x1 + slant, y1, z0), (x0 + slant, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1 + slant, y1, z1), (x0 + slant, y1, z1)]
        f.append(tuple(range(len(p), len(p) + 4)))
        p += [P[k] for k in q]
        c += [col] * 4
    return mesh(name, p, f, c, PLAIN)


box("road", -3.3, 3.3, -2.6, 2.1, -.30, 0, (58, 56, 92), INK)
box("edge", -3.3, 3.3, -2.42, -2.28, 0, .012, (240, 238, 240), INK)
for k in range(4):
    box("dash%d" % k, -3.1 + 1.75 * k, -2.2 + 1.75 * k, 1.05, 1.17, 0, .012, (240, 238, 240), INK)
box("rail_ink", -3.34, 3.34, 1.78, 1.92, .30, .72, INK, INK)
box("rail", -3.3, 3.3, 1.74, 1.80, .35, .67, (232, 230, 242), (170, 170, 204))
for k in range(5):
    x = -2.9 + 1.45 * k
    box("post%d" % k, x - .06, x + .06, 1.82, 1.95, 0, .42, INK, INK)
    box("mark%d" % k, x - .07, x + .07, 1.70, 1.74, .44, .58, (255, 170, 60), (255, 170, 60))


def disc(name, x, y, z, r, col, n=40):
    mesh(name, [(x, y, z)] + [(x + r * math.cos(2 * math.pi * k / n), y, z + r * math.sin(2 * math.pi * k / n)) for k in range(n)],
         [(0, k + 1, (k + 1) % n + 1) for k in range(n)], [col] * (n + 1), PLAIN)


disc("moon_ink", 1.55, 2.62, 2.05, 1.63, INK)
disc("moon", 1.55, 2.60, 2.05, 1.55, (252, 242, 206))
R = random.Random(11)
for k in range(12):  # cherry petals in front and behind: they show the depth
    x, y, z, a = R.uniform(-3.3, 3.3), R.uniform(-2.6, 1.6), R.uniform(.5, 3.2), R.uniform(0, 6.3)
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
    w = 3.9
    h = w * img.size[1] / img.size[0]
    x, y, z = -3.35, -2.0, 1.25
    mesh("title", [(x, y, z), (x + w, y, z), (x + w, y, z + h), (x, y, z + h)], [(0, 1, 2, 3)], [(255, 255, 255)] * 4,
         material("title", img, True), [(0, 0), (1, 0), (1, 1), (0, 1)])
else:
    word("CRAZY", -3.15, -1.2, 2.45, 1.22, (255, 218, 50), (216, 120, 30))
    word("RUNNER", -3.35, -1.5, 1.58, 1.0, (250, 250, 255), (206, 40, 62))

tris = sum(len(p.vertices) - 2 for o in scene.objects if o.type == "MESH" for p in o.data.polygons)
print("BANNER", tris, "triangles")

# ---- pictures, as on the top screen
cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
scene.collection.objects.link(cam)
scene.camera = cam
cam.data.angle = math.radians(38)
scene.render.engine = "BLENDER_EEVEE"
scene.view_settings.view_transform = "Standard"
scene.render.resolution_x, scene.render.resolution_y = 1200, 720
scene.world = bpy.data.worlds.new("w")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = lin((214, 220, 232)) + (1,)
for name, a in (("face", 0), ("left", -14), ("right", 14)):
    a = math.radians(a)
    cam.location = (12.6 * math.sin(a), -12.6 * math.cos(a), 3.0)
    cam.rotation_euler = (Vector((0, 0, 1.45)) - cam.location).to_track_quat("-Z", "Y").to_euler()
    scene.render.filepath = os.path.join(OUT, "banner3d_%s.png" % name)
    bpy.ops.render.render(write_still=True)
bpy.data.objects.remove(cam)
bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, "banner3d.glb"), export_format="GLB", export_yup=True)
print("DONE")
