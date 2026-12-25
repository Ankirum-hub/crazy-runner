"""Paints every texture of the game with shapes and text only (numpy + Blender's own fonts).

Imported by build_models.py. Output in src/gen: atlas.png (1024x1024), sky.png (1024x256, one turn = 180 degrees),
road.png (512x512, tiles lengthways) and matcap.png (256x64: matte, gloss, metal, unlit).
Nothing here is copied from a real brand: every company, shop and sign is invented."""
import bpy, math, os, random
import numpy as np
import driver

SS = 3  # supersampling
INK = (14, 12, 30)
FONT = None
_glyphs = {}


def mix(a, b, t):
    return tuple(a[k] + (b[k] - a[k]) * t for k in range(3))


def text_tris(s, bold):
    """Triangles of a string, 1 unit tall, baseline at 0, y up."""
    global FONT
    if (s, bold) in _glyphs:
        return _glyphs[s, bold]
    if FONT is None:
        d = os.path.join(bpy.utils.system_resource("DATAFILES"), "fonts")
        FONT = bpy.data.fonts.load(os.path.join(d, "Noto Sans CJK Regular.woff2"))
    cu = bpy.data.curves.new("t", "FONT")
    cu.body, cu.font, cu.size, cu.offset, cu.resolution_u = s, FONT, 1.0, bold, 3
    ob = bpy.data.objects.new("t", cu)
    me = ob.to_mesh()
    me.calc_loop_triangles()
    co = np.array([v.co[:2] for v in me.vertices], dtype=np.float32).reshape(-1, 2)
    tr = np.array([t.vertices[:] for t in me.loop_triangles], dtype=np.int32).reshape(-1, 3)
    ob.to_mesh_clear()
    bpy.data.objects.remove(ob)
    bpy.data.curves.remove(cu)
    assert len(tr) or not s.strip(), "no glyphs for " + s
    _glyphs[s, bold] = co[tr]
    return _glyphs[s, bold]


class Cell:
    """A small picture; units are final pixels, y down."""

    def __init__(self, w, h, bg=None, a=1.0):
        self.w, self.h = w, h
        self.px = np.zeros((h * SS, w * SS, 4), np.float32)
        if bg:
            self.px[..., :3], self.px[..., 3] = bg, a

    def _box(self, x0, y0, x1, y1):
        i0, i1 = max(0, int(math.floor(x0 * SS))), min(self.w * SS, int(math.ceil(x1 * SS)))
        j0, j1 = max(0, int(math.floor(y0 * SS))), min(self.h * SS, int(math.ceil(y1 * SS)))
        if i1 <= i0 or j1 <= j0:
            return None
        X, Y = np.meshgrid((np.arange(i0, i1) + 0.5) / SS, (np.arange(j0, j1) + 0.5) / SS)
        return (slice(j0, j1), slice(i0, i1)), X, Y

    def _over(self, sl, m, c, add=False):
        d = self.px[sl]
        m = m[..., None].astype(np.float32)
        c = np.asarray(c, np.float32)
        if add:
            d[..., :3] += c * m
            return
        a = m + d[..., 3:] * (1 - m)
        col = np.where(a > 0, (c * m + d[..., :3] * d[..., 3:] * (1 - m)) / np.maximum(a, 1e-6), c)
        d[..., :3], d[..., 3:] = np.where(m > 0, col, d[..., :3]), a

    def rect(self, x0, y0, x1, y1, c, a=1.0):
        b = self._box(x0, y0, x1, y1)
        if b:
            sl, X, Y = b
            self._over(sl, ((X >= x0) & (X < x1) & (Y >= y0) & (Y < y1)) * a, c)

    def frame(self, x0, y0, x1, y1, w, c, a=1.0):
        self.rect(x0, y0, x1, y0 + w, c, a); self.rect(x0, y1 - w, x1, y1, c, a)
        self.rect(x0, y0 + w, x0 + w, y1 - w, c, a); self.rect(x1 - w, y0 + w, x1, y1 - w, c, a)

    def grad(self, x0, y0, x1, y1, c0, c1, a0=1.0, a1=1.0, horiz=False, bands=0):
        b = self._box(x0, y0, x1, y1)
        if not b:
            return
        sl, X, Y = b
        t = np.clip((X - x0) / (x1 - x0) if horiz else (Y - y0) / (y1 - y0), 0, 1)
        if bands:
            t = np.floor(t * bands) / max(1, bands - 1)
            t = np.clip(t, 0, 1)
        col = np.asarray(c0, np.float32) + (np.asarray(c1, np.float32) - np.asarray(c0, np.float32)) * t[..., None]
        self._over(sl, a0 + (a1 - a0) * t, col)

    def poly(self, pts, c, a=1.0):
        P = np.asarray(pts, np.float32)
        b = self._box(P[:, 0].min(), P[:, 1].min(), P[:, 0].max(), P[:, 1].max())
        if not b:
            return
        sl, X, Y = b
        m = np.zeros(X.shape, bool)
        for (x0, y0), (x1, y1) in zip(P, np.roll(P, -1, 0)):
            if y0 != y1:
                m ^= ((y0 <= Y) != (y1 <= Y)) & (X < (x1 - x0) * (Y - y0) / (y1 - y0) + x0)
        self._over(sl, m * a, c)

    def ell(self, cx, cy, rx, ry, c, a=1.0, rot=0.0):
        r = max(rx, ry)
        b = self._box(cx - r, cy - r, cx + r, cy + r)
        if b:
            sl, X, Y = b
            u, v = X - cx, Y - cy
            co, si = math.cos(rot), math.sin(rot)
            self._over(sl, (((u * co + v * si) / rx) ** 2 + ((v * co - u * si) / ry) ** 2 <= 1) * a, c)

    def glow(self, cx, cy, rx, ry, c, a=1.0, p=2.0, add=False, bands=0):
        b = self._box(cx - rx, cy - ry, cx + rx, cy + ry)
        if b:
            sl, X, Y = b
            t = np.clip(1 - np.sqrt(((X - cx) / rx) ** 2 + ((Y - cy) / ry) ** 2), 0, 1) ** p
            if bands:
                t = np.ceil(t * bands) / bands * (t > 0)
            self._over(sl, t * a, c, add)

    def line(self, x0, y0, x1, y1, w, c, a=1.0, w1=None):
        """w1: width at the far end, for brush strokes"""
        w1 = w if w1 is None else w1
        d = math.hypot(x1 - x0, y1 - y0) or 1
        nx, ny = -(y1 - y0) / d / 2, (x1 - x0) / d / 2
        self.poly([(x0 + nx * w, y0 + ny * w), (x1 + nx * w1, y1 + ny * w1), (x1 - nx * w1, y1 - ny * w1), (x0 - nx * w, y0 - ny * w)], c, a)

    def text(self, s, x, y, h, c, align=0.5, bold=0.008, sx=1.0, a=1.0, fit=None, outline=None):
        """y = vertical centre; h = letter height in pixels; fit = longest width allowed"""
        t = text_tris(s, bold)
        lo, hi = t.reshape(-1, 2).min(0), t.reshape(-1, 2).max(0)
        k = h / (hi[1] - lo[1])
        w = (hi[0] - lo[0]) * k * sx
        if fit and w > fit:
            sx *= fit / w
            w = fit
        if outline:
            for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1), (-.7, -.7), (.7, .7), (-.7, .7), (.7, -.7)):
                self.text(s, x + dx * outline[0], y + dy * outline[0], h, outline[1], align, bold, sx, a)
        q = np.empty_like(t)
        q[..., 0] = (t[..., 0] - lo[0]) * k * sx + x - w * align
        q[..., 1] = y + h / 2 - (t[..., 1] - lo[1]) * k
        for tri in q:
            self.poly(tri, c, a)

    def vtext(self, s, x, y0, y1, size, c, bold=0.008, a=1.0):
        n = len(s)
        for k, ch in enumerate(s):
            cy = y0 + (y1 - y0) * (k + 0.5) / n
            if ch == "ー":
                self.rect(x - size * 0.08, cy - size * 0.42, x + size * 0.08, cy + size * 0.42, c, a)
            else:
                self.text(ch, x, cy, size, c, bold=bold, a=a, fit=size * 1.05)

    def done(self):
        p = self.px.reshape(self.h, SS, self.w, SS, 4)
        a = p[..., 3:].mean((1, 3))
        rgb = (p[..., :3] * p[..., 3:]).mean((1, 3)) / np.maximum(a, 1e-4)
        rgb = np.where(a > 1e-3, rgb, p[..., :3].mean((1, 3)))
        return np.concatenate([np.clip(rgb, 0, 255), np.clip(a, 0, 1) * 255], -1)


def save(path, px):
    h, w = px.shape[:2]
    im = bpy.data.images.new("out", w, h, alpha=True)
    im.colorspace_settings.name = "sRGB"
    im.alpha_mode = "CHANNEL_PACKED"
    im.pixels.foreach_set((px[::-1].astype(np.float32) / 255).ravel())
    im.filepath_raw, im.file_format = path, "PNG"
    im.save()
    bpy.data.images.remove(im)


# ---- atlas -----------------------------------------------------------------------------------
SIZE, PAD = 1024, 4
CELLS = {}  # name -> picture
UV = {}     # name -> (u0, v0, u1, v1) in 1/2048 of the atlas, v down


def cell(name, w, h, bg=None, a=1.0):
    CELLS[name] = Cell(w, h, bg, a)
    return CELLS[name]


def pack():
    out = np.zeros((SIZE, SIZE, 4), np.float32)
    y, shelves = 0, []  # shelf: top, used width
    for name, c in sorted(CELLS.items(), key=lambda q: (-q[1].h, -q[1].w, q[0])):
        w, h = c.w + PAD * 2, c.h + PAD * 2
        shelf = next((s for s in shelves if s[1] + w <= SIZE), None)  # first shelf with room: the tallest cells come first
        if not shelf:
            assert y + h <= SIZE, "atlas is full at " + name
            shelf = [y, 0]
            shelves.append(shelf)
            y += h
        top, x = shelf
        out[top:top + h, x:x + w] = np.pad(c.done(), ((PAD, PAD), (PAD, PAD), (0, 0)), "edge")
        k = 2048 / SIZE
        UV[name] = tuple(int(round(q * k)) for q in (x + PAD + .5, top + PAD + .5, x + PAD + c.w - .5, top + PAD + c.h - .5))
        shelf[1] += w
    print("ATLAS used to row", y, "of", SIZE)
    return out


WARM, COOL, DIM = (255, 206, 118), (176, 226, 240), (52, 58, 104)


def facades():
    R = random.Random(7)

    def base(name, top, bot):
        c = cell(name, 128, 256)
        c.grad(0, 0, 128, 256, top, bot)
        return c

    def lit(p):
        q = R.random()
        return None if q > p else WARM if q < p * 0.7 else COOL

    # A: office with ribbon windows
    c = base("FAC_A", (30, 34, 68), (54, 48, 84))
    for r in range(16):
        y = 5 + r * 15.6
        c.rect(0, y - 3, 128, y - 1.6, (70, 72, 116))
        c.rect(5, y, 123, y + 9, (20, 24, 52))
        x = 5
        on = lit(0.55)
        while x < 122:
            w = R.choice((9.8, 9.8, 19.6))
            if R.random() < 0.4:
                on = lit(0.6)
            if on:
                c.rect(x + .8, y + .8, min(122.4, x + w - .8), y + 8.2, on)
                c.rect(x + .8, y + 5.4, min(122.4, x + w - .8), y + 8.2, mix(on, (170, 90, 60), .45))
            x += w
    # B: block of flats with balconies
    c = base("FAC_B", (42, 38, 66), (78, 60, 82))
    for r in range(14):
        y = 4 + r * 18
        for k in range(4):
            x = 3 + k * 31.5
            c.rect(x, y, x + 28, y + 12, (22, 20, 44))
            on = lit(0.62)
            if on:
                c.rect(x + 3, y + 1.5, x + 15, y + 12, on)
                c.rect(x + 8.6, y + 1.5, x + 9.6, y + 12, mix(on, INK, .6))
                if R.random() < .5:
                    c.rect(x + 3, y + 1.5, x + 7, y + 12, mix(on, (190, 90, 90), .5))
            if R.random() < .35:
                c.rect(x + 18, y + 6.5, x + 25, y + 12, (126, 130, 158)); c.ell(x + 21, y + 9.4, 2, 2, (60, 62, 92))
            c.rect(x - 1.5, y + 9.4, x + 29.5, y + 14.6, (104, 88, 116))
            c.rect(x - 1.5, y + 9.4, x + 29.5, y + 10.4, (158, 134, 150))
    # C: glass tower
    c = base("FAC_C", (18, 30, 66), (40, 62, 104))
    c.poly([(0, 40), (128, -30), (128, 40), (0, 110)], (54, 84, 136), .5)
    c.poly([(0, 150), (128, 80), (128, 100), (0, 170)], (54, 84, 136), .5)
    for r in range(22):
        for k in range(8):
            on = lit(0.26)
            if on:
                c.rect(k * 16 + 1.5, r * 11.6 + 1.5, k * 16 + 14.5, r * 11.6 + 10, mix(on, (60, 80, 130), .12))
    for r in range(23):
        c.rect(0, r * 11.6 - .5, 128, r * 11.6 + .7, (14, 20, 46))
    for k in range(9):
        c.rect(k * 16 - .8, 0, k * 16 + .8, 256, (14, 20, 46))
    # D: narrow building with one shop per floor
    c = base("FAC_D", (38, 30, 58), (66, 46, 74))
    shops = ["スナック 灯", "麻雀 東風", "カラオケ 星", "居酒屋 まる", "喫茶 ミルク", "ビリヤード", "レコード 波", "英会話 ABC", "占い 月", "碁会所"]
    tint = [(196, 62, 72), (40, 110, 150), (214, 132, 44), (120, 60, 140), (46, 128, 96)]
    for r in range(10):
        y = 3 + r * 25.4
        c.rect(6, y, 122, y + 14, (18, 16, 38))
        for k in range(4):
            on = lit(0.75)
            if on:
                c.rect(8 + k * 28.4, y + 1.5, 34.5 + k * 28.4, y + 12.5, on)
                if R.random() < .4:
                    c.rect(8 + k * 28.4, y + 1.5, 34.5 + k * 28.4, y + 6, mix(on, tint[r % 5], .6))
        c.rect(6, y + 14.5, 122, y + 23.5, tint[(r * 3) % 5])
        c.rect(6, y + 14.5, 122, y + 15.5, (255, 226, 190), .7)
        c.text(shops[r], 64, y + 19.6, 6.2, (255, 244, 220), fit=106)
    # E: hotel, small windows
    c = base("FAC_E", (48, 34, 50), (90, 56, 66))
    for r in range(18):
        for k in range(6):
            x, y = 7 + k * 20, 6 + r * 14
            c.rect(x - 1, y - 1, x + 14, y + 9.5, (112, 78, 86))
            on = lit(0.42)
            c.rect(x, y, x + 13, y + 8.5, on or (26, 22, 48))
            if on:
                c.poly([(x, y), (x + 5, y), (x + 2, y + 8.5), (x, y + 8.5)], mix(on, (160, 70, 60), .55))
                c.poly([(x + 13, y), (x + 8, y), (x + 11, y + 8.5), (x + 13, y + 8.5)], mix(on, (160, 70, 60), .55))
    # F: warehouse and works, mostly dark
    c = base("FAC_F", (30, 36, 60), (56, 58, 84))
    for k in range(17):
        c.rect(k * 8 - .5, 0, k * 8 + .5, 256, (22, 26, 48))
    for r in range(6):
        y = 10 + r * 42
        c.rect(0, y + 30, 128, y + 33, (82, 84, 116))
        for k in range(3):
            c.rect(8 + k * 40, y, 40 + k * 40, y + 22, (18, 20, 42))
            on = lit(.5)
            if on:
                for q in range(4):
                    c.rect(9.5 + k * 40 + q * 7.6, y + 1.5, 15.8 + k * 40 + q * 7.6, y + 20.5, mix(on, (90, 70, 90), .15 * q))


def signs():
    V = [("SGN_A", "ラーメン", (184, 34, 42), (255, 238, 206)), ("SGN_B", "ホテル", (28, 40, 92), (176, 222, 255)),
         ("SGN_C", "カラオケ", (250, 236, 206), (190, 40, 84)), ("SGN_D", "居酒屋", (24, 20, 40), (255, 178, 74)),
         ("SGN_E", "薬局", (22, 112, 92), (240, 255, 240)), ("SGN_F", "駐車場", (236, 176, 40), (32, 26, 52))]
    for n, s, bg, fg in V:
        c = cell(n, 32, 112, bg)
        c.grad(0, 0, 32, 112, mix(bg, (255, 255, 255), .16), bg, bands=3)
        c.frame(0, 0, 32, 112, 1.6, fg)
        c.vtext(s, 16, 5, 107, min(22, 84 / len(s)), fg, .012)
    c = cell("AD_A", 128, 64, (20, 34, 80))  # soda
    c.poly([(0, 64), (0, 40), (60, 0), (128, 0), (128, 14), (40, 64)], (44, 132, 176))
    for x, y, r in ((14, 14, 4), (26, 8, 2.4), (20, 26, 2.2), (112, 44, 5), (100, 54, 3), (120, 30, 2.4)):
        c.ell(x, y, r, r, (196, 240, 250)); c.ell(x + r * .15, y + r * .15, r * .68, r * .68, (44, 100, 150))
    c.text("星空サイダー", 66, 27, 19, (255, 250, 236), fit=112, outline=(1.6, INK))
    c.text("HOSHIZORA CIDER", 66, 48, 7, (255, 214, 120), fit=100)
    c = cell("AD_B", 128, 64, (236, 226, 204))  # tyres
    c.rect(0, 46, 128, 64, (186, 36, 44))
    c.ell(26, 27, 20, 20, INK); c.ell(26, 27, 12, 12, (190, 194, 212)); c.ell(26, 27, 4, 4, INK)
    for k in range(5):
        a = k * 2 * math.pi / 5
        c.line(26, 27, 26 + 12 * math.cos(a), 27 + 12 * math.sin(a), 3, INK)
    c.text("峠タイヤ", 86, 24, 20, INK, fit=70)
    c.text("TOUGE TIRES", 64, 55, 9, (255, 244, 224), fit=110)
    c = cell("AD_C", 128, 64, (30, 22, 50))  # electronics
    c.rect(0, 0, 128, 5, (232, 160, 50)); c.rect(0, 59, 128, 64, (232, 160, 50))
    c.text("ミカヅキ電機", 64, 25, 20, (255, 246, 226), fit=116)
    c.text("MIKAZUKI", 64, 47, 10, (255, 188, 84), fit=90)
    c = cell("AD_D", 128, 64, (24, 90, 84))  # tea
    c.ell(100, 34, 24, 24, (232, 236, 200)); c.ell(100, 34, 24, 24, (24, 90, 84), .0)
    c.text("茶", 100, 34, 28, (22, 74, 70))
    c.text("山霧", 40, 24, 24, (240, 246, 222), fit=66)
    c.text("やまぎり茶", 40, 49, 9, (206, 226, 160), fit=66)
    G = (12, 92, 80)
    for n, a, b, num, col in (("ROAD_A", "新宿", "Shinjuku", "4", (240, 244, 236)), ("ROAD_B", "湾岸線", "Bayshore", "B", (255, 214, 72))):
        c = cell(n, 192, 104, G)
        c.frame(2.5, 2.5, 189.5, 101.5, 2, (226, 240, 232))
        c.text(a, 74, 34, 32, (240, 248, 240), fit=112)
        c.text(b, 74, 70, 14, (240, 248, 240), bold=.004, fit=112)
        c.rect(140, 14, 178, 46, col); c.rect(142, 16, 176, 44, G); c.text(num, 159, 30, 20, col)
        c.poly([(159, 54), (174, 72), (164, 72), (164, 92), (154, 92), (154, 72), (144, 72)], (240, 248, 240))
    c = cell("MATRIX", 192, 40, (16, 14, 26))  # orange lamp matrix board
    c.text("渋滞 3km  スピード注意", 96, 20, 20, (255, 150, 40), bold=.0, fit=176)
    for k in range(64):
        c.rect(k * 3, 0, k * 3 + .8, 40, (16, 14, 26))
    for k in range(14):
        c.rect(0, k * 3, 192, k * 3 + .8, (16, 14, 26))


def road_things():
    R = random.Random(3)
    for name, bend in (("WALL", 0), ("WALL_BEND", 1)):
        c = cell(name, 256, 48)
        c.grad(0, 0, 256, 48, (150, 146, 170), (92, 90, 124), bands=4)
        for k in range(4):
            c.rect(k * 64, 0, k * 64 + 1.6, 48, (54, 50, 84))
            c.rect(k * 64 + 1.6, 0, k * 64 + 2.6, 48, (186, 180, 196))
        for k in range(26):  # rain streaks, brushed
            x, l = R.random() * 256, 8 + R.random() * 26
            c.line(x, 0, x + R.uniform(-1, 1), l, R.uniform(1.5, 4), (70, 66, 100), .45, .3)
        c.rect(0, 0, 256, 4.5, (206, 200, 212)); c.rect(0, 4.5, 256, 6, INK)
        c.rect(0, 43, 256, 48, (50, 46, 78))
        if bend:
            c.rect(0, 12, 256, 38, (188, 40, 48))
            for k in range(8):
                x = k * 32
                c.poly([(x + 4, 12), (x + 14, 12), (x + 26, 25), (x + 14, 38), (x + 4, 38), (x + 16, 25)], (250, 242, 226))
            c.rect(0, 11, 256, 12.4, INK); c.rect(0, 37.6, 256, 39, INK)
        else:
            c.rect(0, 20, 256, 24, (226, 214, 200))
            for k in range(4):  # orange reflectors
                c.rect(k * 64 + 28, 17.5, k * 64 + 36, 26.5, INK); c.rect(k * 64 + 29.2, 18.7, k * 64 + 34.8, 25.3, (255, 168, 52))
    c = cell("FENCE", 256, 64, (30, 40, 70), 0)  # noise barrier with see-through panes
    c.rect(0, 0, 256, 5, (118, 124, 156)); c.rect(0, 0, 256, 1.5, (196, 198, 214))
    c.rect(0, 30, 256, 33, (92, 98, 132)); c.rect(0, 58, 256, 64, (92, 98, 132))
    for k in range(4):
        c.rect(k * 64, 0, k * 64 + 7, 64, (84, 90, 124)); c.rect(k * 64, 0, k * 64 + 2, 64, (168, 172, 196))
        for q in (0, 1):  # a few reflections on the panes
            c.line(k * 64 + 24 + q * 16, 57, k * 64 + 40 + q * 16, 34, 5 - q * 2, (120, 150, 190))
    c = cell("GIRDER", 256, 48)
    c.grad(0, 0, 256, 48, (74, 78, 116), (38, 40, 74), bands=3)
    c.rect(0, 0, 256, 3, (150, 152, 180)); c.rect(0, 42, 256, 48, (96, 98, 136))
    for k in range(16):
        c.rect(k * 16, 3, k * 16 + 2, 42, (30, 32, 62))
    c.rect(86, 9, 170, 35, (232, 190, 44)); c.text("制限高 3.8m", 128, 22, 14, INK, fit=78)
    c = cell("RAMP", 96, 256)
    c.grad(0, 0, 96, 256, (238, 146, 44), (206, 104, 36), bands=5)
    for k in range(6):
        y = 14 + k * 42
        c.poly([(8, y + 24), (48, y), (88, y + 24), (88, y + 38), (48, y + 14), (8, y + 38)], (255, 236, 150))
    c.rect(0, 0, 4, 256, (120, 52, 36)); c.rect(92, 0, 96, 256, (120, 52, 36))
    for k in range(40):
        c.line(R.random() * 96, R.random() * 256, R.random() * 96, R.random() * 256, .7, (150, 70, 36), .25)
    c = cell("BOXROOF", 96, 192)  # truck roofs are a road too: clear edges, clear direction
    c.grad(0, 0, 96, 192, (206, 208, 226), (188, 190, 214))
    for k in range(9):
        c.rect(0, k * 24, 96, k * 24 + 1.6, (120, 120, 156)); c.rect(0, k * 24 + 1.6, 96, k * 24 + 3, (232, 234, 244))
    for x in (0, 88):
        c.rect(x, 0, x + 8, 192, (255, 190, 60))
        for k in range(12):
            c.poly([(x, k * 16 + 8), (x + 8, k * 16), (x + 8, k * 16 + 8), (x, k * 16 + 16)], INK)
    c = cell("HAZARD", 128, 16, (248, 196, 40))
    for k in range(-1, 9):
        c.poly([(k * 16, 16), (k * 16 + 8, 16), (k * 16 + 16, 0), (k * 16 + 8, 0)], INK)


def liveries():
    R = random.Random(11)

    def box(name, bg, fn):
        c = cell(name, 256, 96)
        c.grad(0, 0, 256, 96, bg, mix(bg, (60, 60, 110), .35), bands=4)
        fn(c)
        for k in range(33):  # ribs of the box
            c.rect(k * 8 - .4, 0, k * 8 + .4, 96, INK, .16)
        for k in range(9):
            x = R.random() * 256
            c.line(x, 96, x + R.uniform(-3, 3), 96 - R.uniform(8, 26), 5, (70, 60, 90), .3, .5)
        c.rect(0, 0, 256, 3, (236, 236, 244)); c.rect(0, 92, 256, 96, (56, 54, 84))

    def anki(c):
        c.poly([(0, 62), (256, 40), (256, 58), (0, 80)], (28, 74, 168)); c.poly([(0, 82), (256, 60), (256, 65), (0, 87)], (206, 50, 56))
        c.text("ANKI 運輸", 128, 30, 34, (24, 40, 104), fit=200, bold=.013)

    def fish(c):
        c.poly([(0, 96), (0, 66)] + [(k * 16, 62 + 7 * math.sin(k * 1.1)) for k in range(17)] + [(256, 96)], (34, 92, 150))
        for k in range(8):  # brushed waves
            c.ell(16 + k * 32, 76, 13, 9, (232, 240, 246)); c.ell(18 + k * 32, 79, 12, 9, (34, 92, 150))
        c.text("さくら水産", 128, 34, 32, (176, 34, 60), fit=196, bold=.013)

    def night(c):
        c.ell(44, 46, 30, 30, (250, 214, 110)); c.ell(56, 40, 26, 26, (40, 34, 74))
        c.text("月光便", 160, 38, 42, (250, 232, 190), fit=150, bold=.013)
        c.text("NIGHT EXPRESS", 160, 74, 12, (250, 180, 80), fit=140)

    box("BOX_A", (226, 228, 238), anki); box("BOX_B", (214, 226, 234), fish); box("BOX_C", (40, 34, 74), night)
    for n, bg, fg, s in (("DOOR_A", (214, 218, 232), (24, 40, 104), "運"), ("DOOR_B", (206, 220, 230), (176, 34, 60), "鮮"), ("DOOR_C", (44, 38, 80), (250, 206, 110), "月")):
        c = cell(n, 96, 96)
        c.grad(0, 0, 96, 96, bg, mix(bg, (50, 46, 90), .35), bands=3)
        c.frame(1, 1, 95, 95, 2.4, INK); c.rect(47, 0, 49, 96, INK)
        c.ell(48, 40, 24, 24, fg); c.ell(48, 40, 21, 21, bg); c.text(s, 48, 40, 27, fg, bold=.014)
        for x in (38, 56):
            c.rect(x, 6, x + 2, 90, (150, 154, 176)); c.rect(x + 2, 6, x + 2.8, 90, INK)
            c.rect(x - 2, 70, x + 5, 74, (190, 194, 210))
        for y in (12, 48, 82):
            c.rect(1, y, 8, y + 4, (120, 124, 150)); c.rect(88, y, 95, y + 4, (120, 124, 150))
    c = cell("TAIL_TRUCK", 192, 24, (34, 32, 56))
    for s in (0, 1):
        f = (lambda x: x) if not s else (lambda x: 192 - x)
        for a, b, col in ((4, 24, (255, 58, 48)), (26, 46, (255, 58, 48)), (48, 60, (255, 170, 50)), (62, 70, (246, 240, 226))):
            x0, x1 = sorted((f(a), f(b)))
            c.rect(x0, 4, x1, 19, INK); c.rect(x0 + 1, 5, x1 - 1, 18, col); c.rect(x0 + 1, 5, x1 - 1, 9, mix(col, (255, 255, 255), .45))
    c.rect(80, 4, 112, 20, (36, 112, 82)); c.text("品川 88-31", 96, 12, 8, (240, 246, 236), fit=28)


def cars():
    W = (255, 255, 255)

    def side(name, two_door, trim, extra=None):
        """Darkening lines only: the car's paint shows through. Left = rear."""
        c = cell(name, 256, 64, W)
        L = (70, 64, 100)
        c.rect(0, 0, 256, 7, (255, 255, 255)); c.rect(0, 27, 256, 30, (188, 186, 212)); c.rect(0, 30, 256, 31.4, L)
        c.rect(0, 31.4, 256, 64, (214, 212, 232))
        if trim:
            c.rect(0, 40, 256, 45, (60, 56, 84)); c.rect(0, 40, 256, 41.4, (150, 148, 176))
        doors = (96, 166) if two_door else (78, 118, 164)
        for x in doors:
            c.line(x, 0, x - 1.5, 56, 1.6, L)
        c.rect(doors[0], 55, doors[-1], 56.6, L)
        for x in doors[:-1]:
            c.rect(x + 5, 14, x + 18, 19, (90, 86, 116)); c.rect(x + 5, 14, x + 18, 15.4, (246, 246, 250))
        c.rect(222, 34, 232, 39, (255, 170, 70)); c.frame(28, 10, 40, 22, 1.2, L)
        if extra:
            extra(c)
        return c

    c = cell("SIDE_COUPE", 256, 64, W)  # left = rear, top = belt line
    L, K = (84, 80, 116), (20, 20, 34)
    c.rect(0, 0, 256, 5, (255, 255, 255)); c.rect(0, 25, 256, 27, (196, 194, 220))
    c.rect(0, 27, 256, 28.2, L)
    c.line(96, 0, 94, 36, 1.6, L); c.line(171, 0, 172, 36, 1.6, L)
    c.rect(0, 36, 256, 64, (26, 26, 34)); c.rect(0, 35, 256, 38.6, (10, 10, 18)); c.rect(0, 38.6, 256, 39.8, (96, 96, 112))  # always black, whatever the paint
    c.line(94, 40, 94, 55, 1.4, (8, 8, 14)); c.line(172, 40, 172, 55, 1.4, (8, 8, 14)); c.rect(94, 55, 172, 56.2, (8, 8, 14))
    c.rect(100, 11, 114, 17, K); c.rect(100, 11, 114, 12.6, (240, 240, 250))
    c.frame(24, 8, 36, 20, 1.2, L)
    side("SIDE_SEDAN", False, True)
    c = side("SIDE_VAN", False, False)

    def cop(c):
        c.rect(0, 26, 256, 64, (24, 24, 44)); c.rect(0, 26, 256, 28, INK); c.rect(0, 28, 256, 29.6, (70, 70, 110))
    side("SIDE_POLICE", False, False, cop)

    def lamp(c, x, y, r):
        c.ell(x, y, r + 1.8, r + 1.8, (120, 122, 146)); c.ell(x, y, r + .6, r + .6, INK); c.ell(x, y, r, r, (196, 20, 34))
        c.ell(x, y, r * .74, r * .74, (255, 62, 48)); c.ell(x, y, r * .4, r * .4, (255, 190, 130)); c.ell(x - r * .3, y - r * .4, r * .22, r * .16, W)

    def plate(c, x, y, s, taxi=False):
        c.rect(x - 15, y - 8, x + 15, y + 8, INK); c.rect(x - 14, y - 7, x + 14, y + 7, (42, 128, 92) if taxi else (246, 246, 236))
        c.text(s, x, y + 1.6, 7.6, W if taxi else (30, 96, 74), fit=25); c.rect(x - 6, y - 5.6, x + 6, y - 3.8, W if taxi else (30, 96, 74), .8)

    c = cell("REAR_COUPE", 192, 48, (22, 22, 38))
    c.rect(0, 0, 192, 2, (96, 96, 130)); c.rect(0, 35, 192, 48, (28, 28, 38)); c.rect(0, 35, 192, 36, INK)
    for k in range(6):  # louvres on each side of the plate
        c.rect(56, 7 + k * 4.4, 136, 8.4 + k * 4.4, (62, 62, 92))
    c.rect(52, 0, 53.4, 35, INK); c.rect(138.6, 0, 140, 35, INK)
    for x in (15, 38, 154, 177):
        lamp(c, x, 17.5, 12)
    for x0, d in ((3, 1), (143, -1)):  # indicator, reversing lamp, reflector
        parts = [((255, 160, 50), 20), ((190, 190, 206), 11), ((210, 30, 40), 14)]
        x = x0
        for col, w in parts if d > 0 else parts[::-1]:
            c.rect(x, 38, x + w, 45, INK); c.rect(x + .8, 38.8, x + w - .8, 44.2, col); c.rect(x + .8, 38.8, x + w - .8, 40.6, mix(col, W, .4)); x += w + .4
    c.rect(70, 5, 78, 27, INK); c.rect(114, 5, 122, 27, INK)
    c.rect(78, 6, 114, 26, INK); c.rect(79, 7, 113, 25, (246, 246, 236)); c.text("31-86", 96, 17.5, 9, (30, 96, 74), fit=30); c.rect(88, 9, 104, 11, (30, 96, 74), .8)
    c.text("HORIZON", 96, 41.6, 6.4, (214, 218, 234), sx=1.5, fit=62)
    c = cell("SPOILER", 192, 16, W)
    c.rect(0, 12, 192, 16, (150, 146, 178)); c.rect(0, 11, 192, 12, (110, 106, 140))
    c = cell("BADGE", 48, 16, (220, 224, 240), 0); c.text("GT", 14, 8, 11, (226, 230, 244), bold=.02); c.text("31", 35, 8, 11, (240, 52, 56), bold=.02)
    c = cell("NOSE_COUPE", 192, 32, (22, 22, 38))  # slim rectangular lamps, narrow grille
    for x0 in (3, 135):
        c.rect(x0, 3, x0 + 54, 29, (130, 134, 160)); c.rect(x0 + 1.6, 4.6, x0 + 52.4, 27.4, (226, 236, 246))
        for q in range(9):
            c.rect(x0 + 4 + q * 5.6, 4.6, x0 + 4.7 + q * 5.6, 27.4, (164, 176, 204))
        c.ell(x0 + 27, 16, 9, 9, (120, 130, 160)); c.ell(x0 + 27, 16, 7.4, 7.4, (255, 248, 214))
    for q in range(4):
        c.rect(60, 6 + q * 6, 132, 8 + q * 6, (74, 74, 106))
    c.text("ANKI", 96, 16, 8, (220, 50, 54), sx=1.3)
    c = cell("CHIN_COUPE", 192, 48, (40, 40, 50))
    c.rect(0, 0, 192, 3, (96, 96, 112)); c.rect(0, 36, 192, 48, (28, 28, 38)); c.rect(0, 36, 192, 37.4, INK)
    for x0 in (8, 152):
        c.rect(x0, 6, x0 + 32, 15, INK); c.rect(x0 + 1.2, 7.2, x0 + 30.8, 13.8, (255, 140, 44))
        c.rect(x0, 20, x0 + 32, 32, (12, 12, 20))
    c.rect(52, 8, 140, 32, (12, 12, 20)); c.rect(52, 19, 140, 21.4, (40, 40, 50)); c.rect(76, 10, 116, 30, INK); c.rect(77, 11, 115, 29, (246, 246, 236))
    c.text("31-86", 96, 21, 9.6, (30, 96, 74), fit=32); c.text("HORIZON AERO", 30, 42.4, 5.4, (226, 228, 240), fit=46)
    c = cell("REAR_POLICE", 160, 36, (26, 24, 44))
    for x0 in (6, 116):
        c.rect(x0, 6, x0 + 38, 30, INK); c.rect(x0 + 1.5, 7.5, x0 + 36.5, 28.5, (236, 40, 44)); c.rect(x0 + 1.5, 7.5, x0 + 36.5, 14, (255, 120, 96))
        c.rect(x0 + 1.5, 23, x0 + 36.5, 28.5, (255, 168, 60)); c.rect(x0 + 1.5, 17.5, x0 + 36.5, 18.6, INK)
    plate(c, 80, 18, "警-110")
    for n, col, s, taxi in (("REAR_TAXI", (255, 60, 48), "55-07", 1), ("REAR_SEDAN", (255, 52, 52), "19-94", 0)):
        c = cell(n, 160, 36, (150, 150, 176))
        c.rect(0, 0, 160, 2, W); c.rect(0, 31, 160, 36, (70, 68, 100))
        for x0, d in ((4, 1), (112, -1)):
            c.rect(x0, 5, x0 + 44, 27, INK)
            for k, q in enumerate((col, col, (255, 166, 60)) if d > 0 else ((255, 166, 60), col, col)):
                x = x0 + 1.5 + k * 14
                c.rect(x, 6.5, x + 13, 25.5, q); c.rect(x, 6.5, x + 13, 12, mix(q, W, .45))
        plate(c, 80, 17, s, taxi)
    c = cell("REAR_VAN", 160, 36, W)
    for x0 in (3, 143):
        c.rect(x0, 1, x0 + 14, 35, INK); c.rect(x0 + 1.4, 2.4, x0 + 12.6, 18, (255, 52, 48)); c.rect(x0 + 1.4, 2.4, x0 + 12.6, 7, (255, 140, 120))
        c.rect(x0 + 1.4, 19, x0 + 12.6, 26, (255, 170, 60)); c.rect(x0 + 1.4, 27, x0 + 12.6, 33.6, (240, 240, 244))
    c.rect(22, 0, 23.4, 36, (70, 64, 100)); c.rect(136.6, 0, 138, 36, (70, 64, 100)); plate(c, 80, 20, "40-23"); c.rect(66, 5, 94, 8, (90, 86, 116))
    c = cell("REAR_PICKUP", 160, 36, W)
    c.rect(26, 3, 134, 33, (214, 212, 232)); c.frame(26, 3, 134, 33, 1.4, (80, 74, 110))
    for x0 in (2, 140):
        c.rect(x0, 2, x0 + 18, 34, INK); c.rect(x0 + 1.4, 3.4, x0 + 16.6, 18, (255, 52, 48)); c.rect(x0 + 1.4, 3.4, x0 + 16.6, 8, (255, 140, 120)); c.rect(x0 + 1.4, 19, x0 + 16.6, 32.6, (255, 170, 60))
    c.text("ONIKUMA 4x4", 80, 18, 15, (60, 54, 90), fit=100, bold=.014)
    c = cell("FRONT", 160, 32, (30, 28, 50))
    for x0 in (4, 120):
        c.rect(x0, 5, x0 + 36, 25, (150, 152, 176)); c.rect(x0 + 1.5, 6.5, x0 + 34.5, 23.5, (255, 246, 206)); c.rect(x0 + 1.5, 16, x0 + 34.5, 23.5, (240, 214, 150))
    for k in range(5):
        c.rect(44, 6 + k * 4.4, 116, 7.6 + k * 4.4, (110, 110, 142))
    for n, a, b in (("GLASS_REAR", (22, 28, 60), (64, 86, 138)), ("GLASS_SIDE", (20, 26, 56), (56, 78, 130))):
        c = cell(n, 128, 48)
        c.grad(0, 0, 128, 48, b, a, bands=4)
        for x, w in ((26, 13), (46, 5), (96, 8)):  # anime reflections
            c.poly([(x, 48), (x + w, 48), (x + w + 22, 0), (x + 22, 0)], (134, 170, 214), .75)
        if n == "GLASS_REAR":
            for x in (40, 88):  # headrests
                c.ell(x, 40, 9, 11, (16, 16, 38)); c.rect(x - 14, 44, x + 14, 48, (16, 16, 38))
            for k in range(5):
                c.rect(4, 8 + k * 8, 124, 8.7 + k * 8, (150, 120, 120), .35)
        c.frame(0, 0, 128, 48, 1.6, INK)
    c = cell("BONNET", 96, 128, W)
    L = (120, 114, 150)
    c.rect(0, 0, 96, 1.5, L); c.line(12, 128, 18, 0, 1.4, L); c.line(84, 128, 78, 0, 1.4, L)
    c.poly([(30, 128), (36, 20), (60, 20), (66, 128)], (226, 224, 240))
    c = cell("ROOF", 64, 64, W)
    c.frame(3, 3, 61, 61, 1.2, (150, 146, 176)); c.poly([(8, 60), (22, 60), (50, 4), (36, 4)], W)
    for n, rim, spokes in (("WHEEL_SPORT", (232, 236, 246), 6), ("WHEEL_STEEL", (150, 154, 176), 8), ("WHEEL_TRUCK", (176, 178, 196), 10)):
        c = cell(n, 64, 64, (30, 28, 46))
        c.ell(32, 32, 23, 23, INK); c.ell(32, 32, 21.6, 21.6, rim); c.ell(32, 32, 18.5, 18.5, (52, 50, 78))
        for k in range(spokes):
            a = 2 * math.pi * k / spokes
            if spokes == 6 and k == 0:  # crossed-wire mesh
                for q in range(16):
                    b = 2 * math.pi * q / 16
                    for d in (-.62, .62):
                        c.line(32 + 5 * math.cos(b), 32 + 5 * math.sin(b), 32 + 19 * math.cos(b + d), 32 + 19 * math.sin(b + d), 1.35, rim)
            if spokes == 6:
                continue
            if False:
                c.line(32, 32, 32 + 20 * math.cos(a), 32 + 20 * math.sin(a), 8, rim, 1, 5); c.line(32, 32, 32 + 20 * math.cos(a + .1), 32 + 20 * math.sin(a + .1), 2, (150, 152, 180), 1)
            else:
                c.ell(32 + 13.5 * math.cos(a), 32 + 13.5 * math.sin(a), 3, 3, rim)
        if spokes != 6:
            c.ell(32, 32, 10.5, 10.5, rim)
        c.ell(32, 32, 5.5, 5.5, (90, 90, 120)); c.ell(32, 32, 3.6, 3.6, W)
    c = cell("TAXI", 48, 20, (255, 236, 170)); c.frame(0, 0, 48, 20, 1.5, INK); c.text("TAXI", 24, 10, 11, (150, 40, 40), fit=40, bold=.014)
    c = cell("COIN", 64, 64, (250, 190, 40))
    c.ell(32, 32, 31, 31, (190, 110, 24)); c.ell(32, 32, 28, 28, (255, 206, 66)); c.ell(32, 32, 22, 22, (232, 154, 34)); c.ell(33, 33, 20.5, 20.5, (255, 206, 66))
    c.poly([(8, 46), (18, 56), (56, 18), (46, 8)], (255, 240, 170), .7)
    c.ell(32, 32, 8, 8, (150, 80, 24)); c.ell(32.6, 32.6, 6.6, 6.6, (40, 26, 50))


def plants():
    R = random.Random(5)
    c = cell("BLOSSOM", 128, 128, (178, 92, 142))  # lit from below by the road lamps
    for col, n, r in (((132, 66, 128), 70, 9), ((208, 116, 158), 110, 7), ((240, 158, 184), 120, 5), ((255, 212, 214), 90, 3)):
        for _ in range(n):
            x, y, a = R.random() * 128, R.random() * 128, R.random() * 3
            for dx in (-128, 0, 128):
                for dy in (-128, 0, 128):
                    if -r < x + dx < 128 + r and -r < y + dy < 128 + r:
                        c.ell(x + dx, y + dy, r, r * .55, col, 1, a)
    c = cell("LEAVES", 96, 96, (190, 100, 148), 0)  # cut-out sprays around the crown
    for col, n, r, s in (((132, 66, 128), 60, 6, 40), ((214, 122, 162), 80, 5, 40), ((250, 176, 196), 60, 4, 38)):
        for _ in range(n):
            a, d = R.random() * 6.283, math.sqrt(R.random()) * s
            c.ell(48 + d * math.cos(a), 48 + d * math.sin(a), r, r * .55, col, 1, R.random() * 3)
    c = cell("PETAL", 16, 16, (250, 190, 206), 0)
    c.ell(8, 8, 7, 4, (250, 190, 206), 1, .5); c.ell(9.5, 7, 4, 2, (255, 228, 230), 1, .5)


def effects():
    W = (255, 255, 255)
    cell("WHITE", 8, 8, W)
    c = cell("GLOW", 64, 64, W, 0); c.glow(32, 32, 31, 31, W, 1, 2.2)
    c = cell("POOL", 64, 64, W, 0)  # light on the ground: stepped, like the shading
    for r, a in ((31, .34), (24, .36), (15, .4)):
        c.ell(32, 32, r, r, W, a)
    c = cell("BEAM", 64, 128, W, 0)
    for w, a, h in ((31, .22, 0), (24, .26, 16), (16, .3, 34)):
        c.poly([(28, 128), (36, 128), (32 + w, h + 12), (32 + w * .7, h + 2), (32 - w * .7, h + 2), (32 - w, h + 12)], W, a)
    b = np.linspace(0, 1, 128 * SS)[:, None]
    c.px[..., 3] *= b ** .8
    c = cell("SHADOW", 48, 96, W, 0)
    for k in range(5):
        i = k * 1.5
        c.rect(i + 2, i, 46 - i, 96 - i, W, .30); c.rect(i, i + 2, 48 - i, 94 - i, W, .12)
    c = cell("STREAK", 16, 64, W, 0); c.grad(0, 0, 16, 64, W, W, 1, 0)
    c.px[..., 3] *= np.clip(1.3 - np.abs(np.linspace(-1, 1, 16 * SS)) * 1.3, 0, 1)[None, :]
    c = cell("STAR", 48, 48, W, 0)
    c.poly([(24, 0), (27, 21), (48, 24), (27, 27), (24, 48), (21, 27), (0, 24), (21, 21)], W); c.glow(24, 24, 14, 14, W, .8)
    c = cell("PUFF", 96, 96, INK, 0)  # smoke drawn with a brush: ink rim and a curl
    P = [(48, 50, 30), (28, 58, 20), (68, 60, 21), (36, 34, 20), (60, 32, 19)]
    for x, y, r in P:
        c.ell(x, y, r + 3.4, r + 2.6, INK, 1)
    for x, y, r in P:
        c.ell(x, y, r, r, (170, 172, 204))
    for x, y, r in P:
        c.ell(x - 2, y - 4, r * .86, r * .82, (232, 230, 240))
    for k in range(26):
        a = .4 + k * .24
        r = 3 + k * .66
        c.ell(50 + r * math.cos(a), 48 + r * math.sin(a) * .9, .8 + k * .07, .8 + k * .07, (96, 92, 140))
    c = cell("BRUSH", 128, 32, W, 0)  # dry ink stroke
    R = random.Random(9)
    for k in range(15):
        y = 3 + k * 1.85
        c.line(3 + R.random() * 12, y, 128 - R.random() * 60 * abs(k - 7) / 7 - 2, y + R.uniform(-1, 1), 2.4, W, 1, R.uniform(.2, 2))


def paint_sky():
    c = Cell(1024, 256)
    R = random.Random(21)
    stops = [(0, (8, 10, 34)), (90, (15, 18, 58)), (160, (31, 34, 88)), (205, (66, 56, 112)), (232, (120, 82, 122)), (256, (150, 98, 120))]
    n = 26  # soft painted bands
    for k in range(n):
        y = 256 * (k + .5) / n
        for (y0, c0), (y1, c1) in zip(stops, stops[1:]):
            if y0 <= y <= y1:
                c.rect(0, 256 * k / n, 1024, 256 * (k + 1) / n, mix(c0, c1, (y - y0) / (y1 - y0)))
    for _ in range(170):
        x, y, r = R.random() * 1024, R.random() ** 1.4 * 180, R.choice((.55, .55, .7, 1.0))
        c.ell(x, y, r, r, (214, 222, 255), .35 + .65 * R.random())
    for x, y in ((130, 40), (700, 26), (905, 78), (420, 60)):
        c.poly([(x, y - 5), (x + .8, y - .8), (x + 5, y), (x + .8, y + .8), (x, y + 5), (x - .8, y + .8), (x - 5, y), (x - .8, y - .8)], (240, 244, 255))
    mx, my = 610, 122
    c.glow(mx, my, 130, 120, (120, 136, 214), .5, 1.6, bands=7)
    c.ell(mx, my, 30, 30, (250, 244, 216)); c.ell(mx + 5, my + 4, 25, 25, (255, 252, 236))
    for x, y, r in ((-12, -8, 6), (4, 12, 4.4), (-16, 9, 3.4), (12, -12, 3)):
        c.ell(mx + x, my + y, r, r * .9, (228, 220, 196))

    def cloud(cx, cy, w, h, seed):
        r = random.Random(seed)
        puffs = []
        for k in range(int(w / 9)):
            t = (k + .5) / int(w / 9) * 2 - 1
            puffs.append((cx + t * w / 2, cy - r.random() * h * .35 * (1 - t * t), h * (.22 + .34 * (1 - t * t)) * (.7 + r.random() * .6)))
        for dx in (-1024, 0, 1024):
            for dy, col, k in ((0, (112, 116, 176), 1.0), (2.4, (64, 66, 126), .97), (6, (42, 44, 98), .93)):
                for x, y, q in puffs:
                    if y + dy + q * .5 > 0:
                        c.ell(x + dx, y + dy, q * 1.7 * k, q * k, col)
    for a in ((90, 158, 230, 34, 1), (330, 120, 170, 24, 2), (520, 172, 260, 30, 3), (780, 134, 210, 32, 4), (955, 176, 240, 36, 5), (690, 118, 120, 14, 6)):
        cloud(*a)
    # Mount Fuji, pale in the moonlight
    fx, fy = 262, 246
    c.poly([(fx - 190, fy)] + [(fx + 190 * t * (1 if t > 0 else 1), fy - 96 * (1 - abs(t)) ** 1.55 - 0) for t in [q / 20 for q in range(-20, -1)]] +
           [(fx - 11, fy - 86), (fx + 11, fy - 86)] + [(fx + 190 * t, fy - 96 * (1 - abs(t)) ** 1.55) for t in [q / 20 for q in range(2, 21)]] + [(fx + 190, fy)], (74, 74, 142))
    cap = [(fx - 11, fy - 86), (fx + 11, fy - 86), (fx + 36, fy - 60), (fx + 27, fy - 63), (fx + 21, fy - 52), (fx + 12, fy - 64), (fx + 4, fy - 50),
           (fx - 5, fy - 64), (fx - 14, fy - 53), (fx - 22, fy - 64), (fx - 36, fy - 60)]
    c.poly(cap, (188, 194, 230)); c.poly([(fx + 2, fy - 86), (fx + 11, fy - 86), (fx + 36, fy - 60), (fx + 27, fy - 63), (fx + 21, fy - 52), (fx + 12, fy - 64)], (122, 128, 186))
    # three rows of skyline
    for row, (col, h0, h1, dens) in enumerate((((62, 54, 108), 14, 44, .10), ((40, 38, 86), 10, 38, .2), ((22, 22, 56), 5, 26, .3))):
        x = 0.0
        while x < 1024:
            w = R.uniform(9, 26)
            h = R.uniform(h0, h1) * (1.25 if R.random() < .12 else 1)
            if row == 0 and abs(x + w / 2 - fx) < 130:
                h *= .35
            c.rect(x, 250 - h, x + w, 256, col)
            if R.random() < .25:
                c.rect(x + w * .45, 250 - h - 6, x + w * .45 + 1, 250 - h, col)
                if row: c.ell(x + w * .45 + .5, 250 - h - 6, 1, 1, (255, 70, 60))
            yy = 250 - h + 2.5
            while yy < 254:
                xx = x + 1.8
                while xx < x + w - 2:
                    if R.random() < dens:
                        c.rect(xx, yy, xx + 1.5, yy + 1.5, (255, 212, 140) if R.random() < .75 else (170, 216, 240), .6 + .13 * row)
                    xx += 3
                yy += 3.4
            x += w + R.choice((0, 0, 2))
    # a red lattice tower
    tx = 846
    for s in (-1, 1):
        c.line(tx + s * 17, 252, tx + s * 5, 200, 3, (238, 96, 44), 1, 2.4); c.line(tx + s * 5, 200, tx, 146, 2.4, (238, 96, 44), 1, 1)
    for y, w in ((236, 13), (222, 10), (210, 7.4), (200, 5.6), (188, 4), (176, 3)):
        c.rect(tx - w, y - .8, tx + w, y + .8, (255, 150, 70))
    c.rect(tx - 9, 214, tx + 9, 219, (255, 214, 140)); c.rect(tx - 4.4, 181, tx + 4.4, 184.5, (255, 214, 140)); c.rect(tx - .6, 132, tx + .6, 148, (255, 240, 220))
    c.glow(tx, 200, 46, 60, (255, 120, 50), .22, 1.5)
    c.grad(0, 226, 1024, 256, (150, 98, 120), (150, 98, 120), 0, .55)
    return c.done()


def paint_road():
    """14.4 m across, 24 m along. u: left to right, v up = forward."""
    c = Cell(512, 512, (62, 62, 90))
    R = random.Random(2)

    def stroke(x, y, l, w, col, a):
        for dy in (-512, 0, 512):
            c.line(x, y + dy, x + R.uniform(-2, 2), y + dy + l, w, col, a, w * R.uniform(.2, .9))
    for lane in (-1, 0, 1):  # polished wheel tracks
        for s in (-1, 1):
            x = 256 + (lane * 3.6 + s * .78) * 512 / 14.4
            c.rect(x - 11, 0, x + 11, 512, (53, 53, 82)); c.rect(x - 5, 0, x + 5, 512, (47, 48, 77))
    for _ in range(230):
        stroke(R.random() * 512, R.random() * 512, R.uniform(40, 190), R.uniform(1.5, 6), R.choice(((74, 73, 103), (50, 50, 80), (82, 78, 108))), R.uniform(.25, .6))
    for _ in range(900):
        x, y = R.random() * 512, R.random() * 512
        c.ell(x, y, .9, .9, R.choice(((100, 98, 126), (40, 40, 66))), .7)
    for x, y, w, h in ((96, 60, 90, 120), (330, 300, 74, 150)):  # repaired patches
        c.rect(x, y, x + w, y + h, (52, 51, 78), .8); c.frame(x, y, x + w, y + h, 2, (34, 33, 58), .8)
    for pts in ([(210, 20), (222, 70), (214, 120), (230, 170)], [(420, 180), (408, 230), (424, 270)], [(60, 330), (74, 380), (66, 440)]):
        for a, b in zip(pts, pts[1:]):
            c.line(*a, *b, 2, (30, 29, 52), .9)
    c.rect(0, 0, 512, 4, (30, 29, 52)); c.rect(0, 4, 512, 7, (120, 118, 146)); c.rect(0, 7, 512, 11, (30, 29, 52))  # joint
    c.rect(0, 0, 18, 512, (44, 43, 70), .7); c.rect(494, 0, 512, 512, (44, 43, 70), .7)
    return c.done()


def paint_matcap():
    """Shading looked up with the view-space normal. rgb is doubled by the game (128 = plain), alpha = added highlight."""
    n = 64
    out = np.zeros((n, n * 4, 4), np.float32)
    v, u = np.meshgrid((np.arange(n) + .5) / n * 2 - 1, (np.arange(n) + .5) / n * 2 - 1, indexing="ij")
    u, v = u / .94, -v / .94  # v up
    r = np.sqrt(u * u + v * v)
    k = np.minimum(1, .999 / np.maximum(r, 1e-6))
    u, v = u * k, v * k
    z = np.sqrt(np.maximum(0, 1 - u * u - v * v))  # towards the camera
    d = -.42 * u + .80 * v + .43 * z
    step = lambda x, e, w=.035: np.clip((x - e) / w + .5, 0, 1)[..., None]
    shade, mid, lit = (np.array(q, np.float32) for q in ((56, 54, 92), (96, 96, 122), (134, 132, 134)))
    base = shade + (mid - shade) * step(d, .16) + (lit - mid) * step(d, .56)
    rim = step(r, .86, .06) * step(u, .25, .2) * step(v, -.45, .2)
    matte = base + np.array((40, 24, 6), np.float32) * rim
    a = np.zeros((n, n), np.float32)
    out[:, 0:64, :3] = matte
    hl = np.clip(step(d, .90, .03)[..., 0] * 90 + step(d, .975, .02)[..., 0] * 110, 0, 200)
    band = step(v, .30, .03)[..., 0] * (1 - step(v, .42, .03)[..., 0]) * step(z, .3, .1)[..., 0] * 26  # lamp row mirrored in the paint
    out[:, 64:128, :3] = base * 1.04 + np.array((60, 34, 8), np.float32) * rim
    out[:, 64:128, 3] = np.clip(hl + band + rim[..., 0] * 46, 0, 255)
    m = np.where(v[..., None] > .05, 80 + 90 * np.clip(v, 0, 1)[..., None], 150 + 120 * np.clip(v, -1, 0)[..., None])
    out[:, 128:192, :3] = m * np.array((.96, .98, 1.08), np.float32)
    out[:, 128:192, 3] = np.where(np.abs(v - .55) < .1, 130, 0)
    out[:, 192:256, :3] = 128
    out[..., 3] = np.maximum(out[..., 3], 3)  # tex3ds turns fully transparent pixels black
    return np.clip(out, 0, 255)


def paint_all(gen):
    effects(); facades(); signs(); road_things(); liveries(); cars(); plants(); driver.paint_face(cell)
    save(os.path.join(gen, "atlas.png"), pack())
    save(os.path.join(gen, "sky.png"), paint_sky())
    save(os.path.join(gen, "road.png"), paint_road())
    save(os.path.join(gen, "matcap.png"), paint_matcap())
