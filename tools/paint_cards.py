"""Paints the cards of Hinata's album (src/core/garage.h, CARD_): one per outfit, a secret one, and what hides those not won yet.
Usage: python3 tools/paint_cards.py [folder with new pictures <outfit>.png]     Needs pillow, numpy, opencv and the Inter font.
art/cards/<key>.jpg are the pictures without a frame, made for this game with ChatGPT; the key is that of src/core/outfits.c.
art/cards/mask/<key>.png says where she is (white) and where the scenery is: a new picture needs a new mask.
Makes src/gen/card_<key>.png and front_<key>.png (the planes of the card, for the depth), src/gen/cards.png (the small ones),
src/gen/cards.h, the .t3s lists of the console, assets/romfs/cards (what the player can save: .jpg, and .mpo in 3D) and
docs/cards/<key>.jpg for the web page."""
import glob, io, math, os, re, struct, sys
import cv2
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
at = lambda *p: os.path.join(ROOT, *p)
# key: file name of the picture given, colour of the frame; the names and the order come from outfits.c
LOOK = {"school": ("uniform", (232, 64, 84)), "office": ("office-lady", (70, 150, 214)), "racer": ("street-racer", (52, 190, 178)), "maid": ("maid", (186, 176, 222)),
        "hakama": ("hakama", (236, 128, 168)), "idol": ("idol", (255, 110, 196)), "designer": ("designer", (222, 176, 84)), "princess": ("princess-dress", (70, 104, 232)),
        "kimono": ("kimono", (40, 158, 138)), "rabbit": ("bunny-girl", (150, 92, 206))}
SECRET = ("secrete", "SWIMMER")  # file name of its picture, name on the card
GOLD, INK, CREAM = (255, 200, 66), (22, 16, 34), (255, 250, 236)
W, H = 1024, 1536
TW, TH = 42, 63          # a small card
GRID_W, GRID_H = 8, 12   # of her relief
src = open(at("src/core/outfits.c")).read()
order = re.findall(r"(OUT_\w+)", re.search(r"typedef enum \{(.*?)\}", open(at("src/core/outfits.h")).read()).group(1))
rows = {i: (k, n) for i, k, n in re.findall(r'\[(OUT_\w+)\]\s*=\s*\{\s*"(\w+)",\s*"([^"]+)"', src)}
CARDS = [rows[i] for i in order if i != "OUT_CAPYBARA"]  # won with all the cards, it has none of its own


def font(size, style="BlackItalic"):
    for f in glob.glob("/usr/share/fonts/**/Inter-%s.*" % style, recursive=True) + glob.glob(os.path.expanduser("~/Library/Fonts/Inter-%s.*" % style)):
        return ImageFont.truetype(f, size)
    sys.exit("paint_cards: the font Inter %s is missing" % style)


def mixed(a, b, t): return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


def gradient(top, foot):
    t = np.linspace(0, 1, H)[:, None, None]
    return Image.fromarray(np.broadcast_to(np.array(top) * (1 - t) + np.array(foot) * t, (H, W, 3)).astype("uint8"), "RGB")


def mask(inset, radius, s=2):
    m = Image.new("L", (W * s, H * s), 0)
    ImageDraw.Draw(m).rounded_rectangle([inset * s, inset * s, (W - inset) * s - 1, (H - inset) * s - 1], radius * s, fill=255)
    return m.resize((W, H), Image.LANCZOS)


def fitted(im):
    w, h = im.size
    if w * H > h * W: x = (w - h * W // H) // 2; im = im.crop((x, 0, w - x, h))
    else: im = im.crop((0, 0, w, w * H // W))  # the top stays: that is where her face is
    return im.resize((W, H), Image.LANCZOS)


def frame(colour, name, number):
    """everything but the picture, which shows through: ink, a band of colour lit from above, a light line, and the name on a slanted plate"""
    band = Image.new("RGB", (W, H), INK)
    band.paste(gradient(mixed(colour, (255, 255, 255), .45), mixed(colour, INK, .35)), (0, 0), mask(10, 62))
    plate, d = band.copy(), None
    if name:
        d = ImageDraw.Draw(plate)
        y0, y1, k = H - 174, H - 52, 28
        d.polygon([(0, y0 - 12), (W, y0 - 12), (W, H), (0, H)], fill=INK)
        d.polygon([(0, y0), (W, y0), (W, y1), (0, y1)], fill=mixed(colour, INK, .62))
        d.polygon([(0, y0), (196 + k, y0), (196 - k, y1), (0, y1)], fill=colour)
        light = sum(colour) > 440
        d.text((104, (y0 + y1) / 2), number, font=font(74), fill=INK if light else CREAM, anchor="mm")
        size = 82
        while font(size).getlength(name) > W - 350: size -= 2
        d.text(((W + 196) / 2 - 22, (y0 + y1) / 2), name, font=font(size), fill=CREAM, anchor="mm")
    line = Image.new("RGB", (W, H), CREAM)
    window = mask(52, 30)
    if name: ImageDraw.Draw(window).rectangle([0, H - 186, W, H], fill=0)
    art = Image.composite(line, band, mask(44, 36))
    if name:
        low = Image.new("L", (W, H), 0); ImageDraw.Draw(low).rectangle([0, H - 186, W, H], fill=255)
        art.paste(plate, (0, 0), ImageChops.multiply(low, mask(44, 36)))
    art.putalpha(ImageChops.multiply(mask(0, 72), ImageChops.invert(window)))
    return art


def rays(a, b, cx, cy, n=18):
    im = Image.new("RGB", (W, H), a)
    d = ImageDraw.Draw(im)
    for k in range(n):
        p, q = math.tau * k / n, math.tau * (k + .5) / n
        d.polygon([(cx, cy), (cx + 2400 * math.cos(p), cy + 2400 * math.sin(p)), (cx + 2400 * math.cos(q), cy + 2400 * math.sin(q))], fill=b)
    return im


def back():  # a rising sun behind the logo of the game: the picture, what stands in front
    top = Image.new("RGBA", (W, H), (255, 90, 170, 0))
    ImageDraw.Draw(top).ellipse([W / 2 - 330, H / 2 - 330, W / 2 + 330, H / 2 + 330], fill=(255, 90, 170, 255), outline=INK + (255,), width=12)
    logo = Image.open(at("art/logo.png")).convert("RGBA")
    logo = logo.crop(logo.getbbox())
    logo = logo.resize((840, round(logo.height * 840 / logo.width)), Image.LANCZOS)
    top.alpha_composite(logo, ((W - 840) // 2, (H - logo.height) // 2))
    return rays((52, 36, 92), (66, 46, 116), W / 2, H / 2), top


def mystery():  # the secret card before it is won
    im = rays((64, 40, 20), (92, 60, 24), W / 2, H * .44)
    glow = Image.new("L", (W, H), 0)
    ImageDraw.Draw(glow).ellipse([W / 2 - 300, H * .44 - 300, W / 2 + 300, H * .44 + 300], fill=190)
    im.paste((255, 176, 60), (0, 0), glow.filter(ImageFilter.GaussianBlur(110)))
    top = Image.new("RGBA", (W, H), INK + (0,))
    ImageDraw.Draw(top).text((W / 2 - 14, H * .44), "?", font=font(760), fill=CREAM, stroke_width=26, stroke_fill=INK, anchor="mm")
    return im, top


def layers(key):
    """The picture in two: what is behind her, with the hole she leaves filled from its edges, and herself. Her pixels stay as they are."""
    im = np.asarray(fitted(Image.open(at("art/cards", key + ".jpg")).convert("RGB")))
    a = np.asarray(Image.open(at("art/cards/mask", key + ".png")).resize((W, H), Image.BICUBIC))
    s = (512, 768)
    small_im = cv2.resize(im, s, interpolation=cv2.INTER_AREA)
    hole = cv2.dilate((cv2.resize(a, s) > 20).astype("uint8"), cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (9, 9)))
    fill = cv2.resize(cv2.inpaint(small_im, hole, 9, cv2.INPAINT_TELEA), (W, H), interpolation=cv2.INTER_CUBIC)
    m = cv2.GaussianBlur(cv2.resize(hole * 255, (W, H)).astype("float32") / 255, (0, 0), 3)[..., None]
    behind = (im * (1 - m) + fill * m).astype("uint8")
    # her own colour up to the edge, without the one of the scenery that shone through
    solid = cv2.erode((cv2.resize(a, s) > 235).astype("uint8"), np.ones((3, 3), "uint8"))
    near = cv2.dilate(solid, np.ones((25, 25), "uint8"))
    spread = cv2.resize(cv2.inpaint(small_im, ((solid == 0) & (near > 0)).astype("uint8"), 3, cv2.INPAINT_TELEA), (W, H), interpolation=cv2.INTER_CUBIC)
    t = np.clip(a.astype("float32") / 255, 0, 1)[..., None]
    her = (im * t + spread * (1 - t)).astype("uint8")
    return Image.fromarray(behind), Image.fromarray(np.dstack([her, a]))


def relief(top):
    """how far each point of a grid comes forward, 0 to 255: the middle of her more than her edges"""
    a = np.asarray(top.getchannel("A")).astype("float32") / 255
    b = cv2.GaussianBlur(np.pad(a, 300, mode="edge"), (0, 0), 85)[300:-300, 300:-300]
    b = np.clip((b - .35) / .6, 0, 1)
    return np.round(255 * b * b * (3 - 2 * b)).astype(int)[np.linspace(0, H - 1, GRID_H + 1).astype(int)][:, np.linspace(0, W - 1, GRID_W + 1).astype(int)]


def flat(behind, top, edge):
    im = behind.convert("RGBA")
    im.alpha_composite(top)
    im.putalpha(mask(0, 72))
    im.alpha_composite(edge)
    return im


def eye_picture(behind, top, edge, colour, e):
    """640x480 as one eye (e: -1 left, 1 right) sees the card: three planes one behind the other, and her relief"""
    w, h = 296, 444
    x0, y0 = (640 - w) // 2, (480 - h) // 2
    t = np.linspace(0, 1, 480)[:, None, None]
    out = np.broadcast_to(np.array(mixed((14, 10, 28), colour, .10)) * (1 - t) + np.array(mixed((14, 10, 28), colour, .42)) * t, (480, 640, 3)).astype("float32")
    def over(im, grow, move):  # move: in pixels to the right, a number or a picture of them
        k = 4 / 1.0
        a = np.asarray(im.resize((w * 2, h * 2), Image.LANCZOS).convert("RGBA")).astype("float32")
        a[..., :3] *= a[..., 3:] / 255
        yy, xx = np.mgrid[0:h * 2, 0:w * 2].astype("float32")
        cx, cy = w - .5, h - .5
        a = cv2.remap(a, (xx - cx) / grow + cx - 2 * move, (yy - cy) / grow + cy, cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE)
        return cv2.resize(a, (w, h), interpolation=cv2.INTER_AREA)
    r = relief(top).astype("float32") / 255
    lift = cv2.resize(r, (w * 2, h * 2), interpolation=cv2.INTER_CUBIC)
    inside = np.asarray(mask(20, 52).resize((w, h), Image.LANCZOS)).astype("float32")[..., None] / 255
    card = np.zeros((h, w, 3), "float32")
    card = over(behind, 1.07, e * 7)[..., :3]
    f = over(top, 1.02, e * (3.4 - 2.6 * lift)); card = card * (1 - f[..., 3:] / 255) + f[..., :3]
    box = out[y0:y0 + h, x0:x0 + w] = out[y0:y0 + h, x0:x0 + w] * (1 - inside) + card * inside
    f = over(edge, 1, 0 * lift); out[y0:y0 + h, x0:x0 + w] = box * (1 - f[..., 3:] / 255) + f[..., :3]
    return Image.fromarray(np.clip(out, 0, 255).astype("uint8"))


def mpo(left, right):
    """Two JPEG pictures in one file, as CIPA DC-007 describes: an MP index in the first, MP attributes in both."""
    def jpeg(im):
        b = io.BytesIO(); im.save(b, "JPEG", quality=88, subsampling="4:2:0", dpi=(72, 72)); return b.getvalue()
    def exif():
        t = lambda tag, kind, n, v: struct.pack("<HHI", tag, kind, n) + v
        soft = b"Crazy Runner\0"
        at_soft = 8 + 2 + 5 * 12 + 4
        at_res = at_soft + len(soft) + 1
        sub = at_res + 8
        d = struct.pack("<H", 5) + t(0x011A, 5, 1, struct.pack("<I", at_res)) + t(0x011B, 5, 1, struct.pack("<I", at_res)) + t(0x0128, 3, 1, struct.pack("<HH", 2, 0)) + t(0x0131, 2, len(soft), struct.pack("<I", at_soft)) + t(0x8769, 4, 1, struct.pack("<I", sub)) + bytes(4)
        d += soft + b"\0" + struct.pack("<II", 72, 1)
        d += struct.pack("<H", 4) + t(0x9000, 7, 4, b"0220") + t(0xA001, 3, 1, struct.pack("<HH", 1, 0)) + t(0xA002, 4, 1, struct.pack("<I", 640)) + t(0xA003, 4, 1, struct.pack("<I", 480)) + bytes(4)
        d = b"Exif\0\0II*\0" + struct.pack("<I", 8) + d
        return b"\xff\xe1" + struct.pack(">H", len(d) + 2) + d
    def attributes(n, base):  # the directory of picture n, at `base` in the block
        t = lambda tag, kind, count, v: struct.pack("<HHI", tag, kind, count) + v
        first = b"" if n == 1 else t(0xB000, 7, 4, b"0100")
        k = 4 if n == 1 else 5
        far = base + 2 + k * 12 + 4
        return struct.pack("<H", k) + first + t(0xB101, 4, 1, struct.pack("<I", n)) + t(0xB204, 4, 1, struct.pack("<I", 1)) + t(0xB205, 10, 1, struct.pack("<I", far)) + t(0xB206, 5, 1, struct.pack("<I", far + 8)) + bytes(4) + struct.pack("<iiII", 0, 1, 65, 1000)
    body = [jpeg(left), jpeg(right)]
    ex = exif()
    strip = lambda j: j[2:] if j[2:4] != b"\xff\xe0" else j[4 + struct.unpack(">H", j[4:6])[0]:]  # Exif takes the place of JFIF
    body = [strip(j) for j in body]
    def block(d): d = b"MPF\0" + d; return b"\xff\xe2" + struct.pack(">H", len(d) + 2) + d
    second = b"\xff\xd8" + ex + block(b"II*\0" + struct.pack("<I", 8) + attributes(2, 8)) + body[1]
    entries_at = 8 + 2 + 3 * 12 + 4
    def index(size1, offset2):
        t = lambda tag, kind, n, v: struct.pack("<HHI", tag, kind, n) + v
        d = struct.pack("<H", 3) + t(0xB000, 7, 4, b"0100") + t(0xB001, 4, 1, struct.pack("<I", 2)) + t(0xB002, 7, 32, struct.pack("<I", entries_at)) + struct.pack("<I", entries_at + 32)
        d += struct.pack("<IIIHH", 0x20020002, size1, 0, 0, 0) + struct.pack("<IIIHH", 0x00020002, len(second), offset2, 0, 0)  # two views, the first one stands for both
        return block(b"II*\0" + struct.pack("<I", 8) + d + attributes(1, entries_at + 32))
    head = b"\xff\xd8" + ex
    size = len(head) + len(index(0, 0)) + len(body[0])
    return head + index(size, size - (len(head) + 8)) + body[0] + second


def small(im):
    t = Image.new("RGBA", (TW, TH), INK + (255,))
    t.paste(im.resize((TW, TH), Image.LANCZOS), (0, 0))
    return t


def main():
    if len(sys.argv) > 1:
        for key, (name, _) in [*LOOK.items(), ("secret", SECRET)]:
            p = os.path.join(sys.argv[1], name + ".png")
            if os.path.exists(p): Image.open(p).convert("RGB").save(at("art/cards", key + ".jpg"), quality=93, subsampling=0)
    sheet = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
    for d in ("assets/romfs/cards", "docs/cards"): os.makedirs(at(d), exist_ok=True)
    made, grids = {}, []
    everything = [(k, n, "%02d" % (i + 1), LOOK[k][1]) for i, (k, n) in enumerate(CARDS)] + [("secret", SECRET[1], "%02d" % (len(CARDS) + 1), GOLD), ("back", None, None, (150, 120, 210)), ("mystery", "SECRET CARD", "??", GOLD)]
    for key, name, number, colour in everything:
        if key not in ("back", "mystery") and not os.path.exists(at("art/cards", key + ".jpg")): sys.exit("paint_cards: no picture for " + key)
        behind, top = back() if key == "back" else mystery() if key == "mystery" else layers(key)
        edge = frame(colour, name, number)
        made[key] = (behind, top, edge)
        grids.append(relief(top))
        behind.resize((256, 512), Image.LANCZOS).save(at("src/gen/card_%s.png" % key), optimize=True)
        front = Image.new("RGBA", (512, 512))
        for x, im in ((0, top), (256, edge)):  # the colours apart from the alpha: no dark rim
            c = im.convert("RGB").resize((256, 512), Image.LANCZOS); c.putalpha(im.getchannel("A").resize((256, 512), Image.LANCZOS)); front.paste(c, (x, 0))
        front.save(at("src/gen/front_%s.png" % key), optimize=True)
        open(at("src/platform/n3ds/gfx/card_%s.t3s" % key), "w").write("-f etc1 -q high -m triangle ../../../gen/card_%s.png\n" % key)
        open(at("src/platform/n3ds/gfx/front_%s.t3s" % key), "w").write("-f etc1a4 -q high -m triangle ../../../gen/front_%s.png\n" % key)
        whole = behind if key in ("back", "mystery") else fitted(Image.open(at("art/cards", key + ".jpg")).convert("RGB"))  # the picture itself, not put together again
        if key == "mystery": whole = Image.alpha_composite(behind.convert("RGBA"), top)
        if key != "back":
            i = len(CARDS) + (key == "mystery") if key in ("secret", "mystery") else [k for k, _ in CARDS].index(key)
            sheet.paste(small(whole), (i % 6 * TW, i // 6 * TH))
        if key in ("back", "mystery"): continue
        web = Image.new("RGB", (W, H), (255, 255, 255)); web.paste(flat(whole, Image.new("RGBA", (W, H)), edge), (0, 0), mask(0, 72))
        web = web.resize((640, 960), Image.LANCZOS)
        web.save(at("assets/romfs/cards", key + ".jpg"), quality=86)
        if key in LOOK: web.save(at("docs/cards", key + ".jpg"), quality=86)  # the secret one stays out of the web page
        open(at("assets/romfs/cards", key + ".mpo"), "wb").write(mpo(*[eye_picture(behind, top, edge, colour, e) for e in (-1, 1)]))
    sheet.save(at("src/gen/cards.png"), optimize=True)
    open(at("src/platform/n3ds/gfx/cards.t3s"), "w").write("-f rgb565 ../../../gen/cards.png\n")
    o = ["/* Made by tools/paint_cards.py. Do not edit by hand. */", "#ifndef CR_CARDS_GEN_H", "#define CR_CARDS_GEN_H",
         "/* card_*.png what is behind her, front_*.png herself and the frame: the outfits in their order, the secret one, the back of an outfit's card not won yet, the same for the secret one */",
         "#define CARD_FILES(X) " + " ".join("X(%s)" % k for k in made),
         "#define CARD_SECRET_NAME \"%s\"" % SECRET[1],
         "#define CARD_SMALL_W %d" % TW, "#define CARD_SMALL_H %d" % TH,
         "#define CARD_SMALL_U(i) ((i) %% 6 * %d)   /* in cards.png, in the units of Vtx */" % (TW * 8), "#define CARD_SMALL_V(i) ((i) / 6 * %d)" % (TH * 16),
         "#define CARD_COLOURS " + ", ".join("{ %d, %d, %d }" % c for c in [LOOK[k][1] for k, _ in CARDS] + [GOLD]),
         "#define CARD_GRID_W %d" % GRID_W, "#define CARD_GRID_H %d" % GRID_H,
         "/* how far she comes forward, for each picture of CARD_FILES, from the top left */", "#define CARD_RELIEF \\",
         ", \\\n".join("    { " + ", ".join(str(v) for v in g.ravel()) + " }" for g in grids), "#endif", ""]
    open(at("src/gen/cards.h"), "w", newline="\n").write("\n".join(o))


if __name__ == "__main__": main()
