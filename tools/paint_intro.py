"""Paints what the title screen of the console needs from the two pictures of Hinata by the road: python3 tools/paint_intro.py
Needs pillow, numpy and opencv. art/intro/wide.jpg (while the game loads) and near.jpg (the title) are 1536x1024, without the logo.
art/intro/<name>-her.png and <name>-car.png say where she and the car are (white): a new picture needs new ones, and new numbers
below and in src/core/intro_view.h (where the lights are, how the two pictures fit together).
Makes src/gen/intro_<name>.png (the scenery, with what they hide filled in), intro_<name>_top.png (the two of them),
intro_fx.png (mist, glow, the logo) and intro.h (how near each point of the scenery is, for the depth)."""
import os
import cv2
import numpy as np
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
at = lambda *p: os.path.join(ROOT, *p)
TW, TH = 512, 341        # the picture in its 512x512 texture
GW, GH = 12, 8           # cells of the grid of depths
# horizon; foot of the guard rail: (x, how near); its top edge and its foot: (x, y)
SHOT = {"wide": dict(horizon=600, rail=((835, .22), (940, .5), (1190, .85), (1536, 1)), top=((835, 605), (1130, 665), (1536, 740)), foot=((835, 720), (940, 790), (1190, 930), (1536, 1040))),
        "near": dict(horizon=485, rail=((800, .25), (930, .55), (1230, .9), (1536, 1)), top=((800, 500), (1200, 585), (1536, 650)), foot=((800, 640), (930, 745), (1230, 945), (1536, 1060)))}


def small(a): return cv2.resize(a, (TW, TH), interpolation=cv2.INTER_AREA)


def sheet(a):  # the free rows repeat the last one
    return np.concatenate([a, np.repeat(a[-1:], 512 - TH, axis=0)])


def nearness(x, y, s):  # 1 = in the plane of the screen, 0 = endlessly far
    ground = .12 + .88 * (y - s["horizon"]) / (1000 - s["horizon"])
    left, right = max(0, (520 - x) / 520), max(0, (x - 1000) / 536)
    n = max(.08, ground, .08 + .4 * left, .08 + .45 * right)
    if x > s["rail"][0][0] and y > np.interp(x, *zip(*s["top"])) - 20:
        r = np.interp(x, *zip(*s["rail"]))
        n = max(ground, r) if y > np.interp(x, *zip(*s["foot"])) else r
    return min(1, n)


head = ["/* Made by tools/paint_intro.py: how near each corner of the grid is, 255 = in the plane of the screen. */",
        "#define INTRO_GRID_W %d" % GW, "#define INTRO_GRID_H %d" % GH, "#define INTRO_V %d /* the foot of the picture in its texture */" % round(2048 * TH / 512),
        "static const u8 INTRO_NEAR[2][(INTRO_GRID_W + 1) * (INTRO_GRID_H + 1)] = {"]
for name, s in SHOT.items():
    im = np.asarray(Image.open(at("art/intro", name + ".jpg")).convert("RGB"))
    a = np.maximum(*[np.asarray(Image.open(at("art/intro", "%s-%s.png" % (name, k))).convert("L")) for k in ("her", "car")])
    im2, a2 = small(im), small(a)
    hole = cv2.dilate((a2 > 8).astype("uint8"), np.ones((5, 5), "uint8"))
    fill = cv2.inpaint(im2, hole, 7, cv2.INPAINT_TELEA)
    Image.fromarray(sheet(fill)).save(at("src/gen", "intro_%s.png" % name), optimize=True)
    # their own colour up to the edge, without the scenery that shone through
    solid = cv2.erode((a2 > 235).astype("uint8"), np.ones((2, 2), "uint8"))
    near = cv2.dilate(solid, np.ones((13, 13), "uint8"))
    spread = cv2.inpaint(im2, ((solid == 0) & (near > 0)).astype("uint8"), 3, cv2.INPAINT_TELEA)
    t = a2[..., None].astype("float32") / 255
    top = np.dstack([(im2 * t + spread * (1 - t)).astype("uint8"), a2])
    low = sheet(top); low[TH:, :, 3] = 0
    Image.fromarray(low).save(at("src/gen", "intro_%s_top.png" % name), optimize=True)
    # the grid: a mean around each corner, so that nothing folds
    m = np.array([[nearness(x, y, s) for x in range(0, 1537, 16)] for y in range(0, 1025, 16)], "float32")
    m = cv2.GaussianBlur(m, (0, 0), 2.6, borderType=cv2.BORDER_REPLICATE)
    g = m[np.linspace(0, 64, GH + 1).astype(int)][:, np.linspace(0, 96, GW + 1).astype(int)]
    head.append("    { " + ",\n      ".join(", ".join("%d" % round(255 * v) for v in r) for r in g) + " },")
head.append("};")
open(at("src/gen/intro.h"), "w").write("\n".join(head) + "\n")

fx = np.zeros((256, 512, 4), "uint8"); fx[..., :3] = 255
rng = np.random.default_rng(3)  # mist: clouds that close on themselves from left to right
m = np.zeros((128, 512), "float32")
for _ in range(26):
    x, y, r, h = rng.integers(0, 512), rng.integers(44, 84), rng.integers(40, 95), rng.integers(7, 17)
    yy, xx = np.mgrid[0:128, 0:512]
    d = np.minimum(abs(xx - x), 512 - abs(xx - x))
    m += .5 * np.exp(-(d / r) ** 2 * 2 - ((yy - y) / h) ** 2)
m = 1 - np.exp(-m)
yy = np.arange(128)[:, None]
fx[:128, :, 3] = 255 * m / m.max() * np.clip(np.minimum(yy - 4, 122 - yy) / 24, 0, 1)
yy, xx = np.mgrid[0:64, 0:64]
d = np.hypot(xx - 31.5, yy - 31.5) / 31
fx[130:194, 264:328, 3] = 255 * np.clip(1 - d, 0, 1) ** 2
logo = Image.open(at("art/logo.png")).convert("RGBA"); logo = logo.crop(logo.getbbox())
h = round(logo.height * 252 / logo.width)
p = np.asarray(logo).astype("float32"); p[..., :3] *= p[..., 3:] / 255  # no dark or white rim when it is made smaller
p = cv2.resize(p, (252, h), interpolation=cv2.INTER_AREA)
p[..., :3] = np.where(p[..., 3:] > 0, p[..., :3] * 255 / np.maximum(p[..., 3:], 1), 0)
fx[130:254, :258, :3] = (30, 12, 40)
fx[132:132 + h, 2:254] = np.clip(p, 0, 255).astype("uint8")
Image.fromarray(fx).save(at("src/gen/intro_fx.png"), optimize=True)
print("logo 252 x %d" % h)
