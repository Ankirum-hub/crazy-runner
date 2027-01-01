"""Paints the cards of Hinata's album (src/core/garage.h, CARD_): one per outfit, a secret one, and what hides those not won yet.
Usage: python3 tools/paint_cards.py [folder with new pictures <outfit>.png]     Needs pillow, numpy and the Inter font.
art/cards/<key>.jpg are the pictures without a frame, made for this game with ChatGPT; the key is that of src/core/outfits.c.
Makes src/gen/card_<key>.png (256x512, drawn 2:3 by the game), src/gen/cards.png (the small ones), src/gen/cards.h, the .t3s
lists of the console and docs/cards/<key>.jpg for the web page."""
import glob, math, os, re, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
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
src = open(at("src/core/outfits.c")).read()
order = re.findall(r"(OUT_\w+)", re.search(r"typedef enum \{(.*?)\}", open(at("src/core/outfits.h")).read()).group(1))
rows = {i: (k, n) for i, k, n in re.findall(r'\[(OUT_\w+)\]\s*=\s*\{\s*"(\w+)",\s*"([^"]+)"', src)}
CARDS = [rows[i] for i in order]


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


def framed(im, colour, name, number):
    """ink, a band of colour lit from above, a light line, the picture, and the name on a slanted plate"""
    out = Image.new("RGB", (W, H), INK)
    out.paste(gradient(mixed(colour, (255, 255, 255), .45), mixed(colour, INK, .35)), (0, 0), mask(10, 62))
    out.paste(CREAM, (0, 0), mask(44, 36))
    out.paste(im, (0, 0), mask(52, 30))
    if name:
        d = ImageDraw.Draw(out)
        y0, y1, k = H - 174, H - 52, 28
        d.polygon([(0, y0 - 12), (W, y0 - 12), (W, H), (0, H)], fill=INK)
        d.polygon([(0, y0), (W, y0), (W, y1), (0, y1)], fill=mixed(colour, INK, .62))
        d.polygon([(0, y0), (196 + k, y0), (196 - k, y1), (0, y1)], fill=colour)
        light = sum(colour) > 440
        d.text((104, (y0 + y1) / 2), number, font=font(74), fill=INK if light else CREAM, anchor="mm")
        size = 82
        while font(size).getlength(name) > W - 350: size -= 2
        d.text(((W + 196) / 2 - 22, (y0 + y1) / 2), name, font=font(size), fill=CREAM, anchor="mm")
        edge = Image.new("RGB", (W, H), INK)  # the sides of the frame come back over the plate
        edge.paste(gradient(mixed(colour, (255, 255, 255), .45), mixed(colour, INK, .35)), (0, 0), mask(10, 62))
        hole = mask(44, 36)
        out = Image.composite(out, edge, hole)
    out.putalpha(mask(0, 72))
    return out


def rays(a, b, cx, cy, n=18):
    im = Image.new("RGB", (W, H), a)
    d = ImageDraw.Draw(im)
    for k in range(n):
        p, q = math.tau * k / n, math.tau * (k + .5) / n
        d.polygon([(cx, cy), (cx + 2400 * math.cos(p), cy + 2400 * math.sin(p)), (cx + 2400 * math.cos(q), cy + 2400 * math.sin(q))], fill=b)
    return im


def back():  # a rising sun behind the logo of the game
    im = rays((52, 36, 92), (66, 46, 116), W / 2, H / 2)
    d = ImageDraw.Draw(im)
    d.ellipse([W / 2 - 330, H / 2 - 330, W / 2 + 330, H / 2 + 330], fill=(255, 90, 170), outline=INK, width=12)
    logo = Image.open(at("art/logo.png")).convert("RGBA")
    logo = logo.crop(logo.getbbox())
    logo = logo.resize((840, round(logo.height * 840 / logo.width)), Image.LANCZOS)
    im.paste(logo, ((W - 840) // 2, (H - logo.height) // 2), logo)
    return im


def mystery():  # the secret card before it is won
    im = rays((64, 40, 20), (92, 60, 24), W / 2, H * .44)
    glow = Image.new("L", (W, H), 0)
    ImageDraw.Draw(glow).ellipse([W / 2 - 300, H * .44 - 300, W / 2 + 300, H * .44 + 300], fill=190)
    im.paste((255, 176, 60), (0, 0), glow.filter(ImageFilter.GaussianBlur(110)))
    ImageDraw.Draw(im).text((W / 2 - 14, H * .44), "?", font=font(760), fill=CREAM, stroke_width=26, stroke_fill=INK, anchor="mm")
    return im


def small(im, colour):
    t = Image.new("RGBA", (TW, TH), INK + (255,))
    t.paste(im.resize((TW, TH), Image.LANCZOS), (0, 0))
    return t


def main():
    if len(sys.argv) > 1:
        for key, (name, _) in [*LOOK.items(), ("secret", SECRET)]:
            p = os.path.join(sys.argv[1], name + ".png")
            if os.path.exists(p): Image.open(p).convert("RGB").save(at("art/cards", key + ".jpg"), quality=93, subsampling=0)
    sheet = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
    full = {}
    for i, (key, name) in enumerate(CARDS):
        p = at("art/cards", key + ".jpg")
        if not os.path.exists(p): sys.exit("paint_cards: no picture for " + key)
        im, colour = fitted(Image.open(p).convert("RGB")), LOOK[key][1]
        full[key] = framed(im, colour, name, "%02d" % (i + 1))
        sheet.paste(small(im, colour), (i % 6 * TW, i // 6 * TH))
    im = fitted(Image.open(at("art/cards/secret.jpg")).convert("RGB"))
    full["secret"] = framed(im, GOLD, SECRET[1], "%02d" % (len(CARDS) + 1))
    full["back"] = framed(back(), (150, 120, 210), None, None)
    full["mystery"] = framed(mystery(), GOLD, "SECRET CARD", "??")
    for i, im in ((len(CARDS), im), (len(CARDS) + 1, mystery())): sheet.paste(small(im, GOLD), (i % 6 * TW, i // 6 * TH))
    sheet.save(at("src/gen/cards.png"), optimize=True)
    for key, im in full.items():
        im.resize((256, 512), Image.LANCZOS).save(at("src/gen/card_%s.png" % key), optimize=True)
        open(at("src/platform/n3ds/gfx/card_%s.t3s" % key), "w").write("-f etc1a4 -q high -m triangle ../../../gen/card_%s.png\n" % key)
        if key in LOOK:  # the secret one stays out of the web page
            web = Image.new("RGB", (W, H), (255, 255, 255)); web.paste(im, (0, 0), im)
            web.resize((640, 960), Image.LANCZOS).save(at("docs/cards", key + ".jpg"), quality=88)
    open(at("src/platform/n3ds/gfx/cards.t3s"), "w").write("-f rgb565 ../../../gen/cards.png\n")
    o = ["/* Made by tools/paint_cards.py. Do not edit by hand. */", "#ifndef CR_CARDS_GEN_H", "#define CR_CARDS_GEN_H",
         "#define CARD_FILES(X) " + " ".join("X(%s)" % k for k in full) + " /* card_*.png: the outfits in their order, the secret one, the back of an outfit's card not won yet, the same for the secret one */",
         "#define CARD_SECRET_NAME \"%s\"" % SECRET[1],
         "#define CARD_SMALL_W %d" % TW, "#define CARD_SMALL_H %d" % TH,
         "#define CARD_SMALL_U(i) ((i) %% 6 * %d)   /* in cards.png, in the units of Vtx */" % (TW * 8), "#define CARD_SMALL_V(i) ((i) / 6 * %d)" % (TH * 16),
         "#define CARD_COLOURS " + ", ".join("{ %d, %d, %d }" % c for c in [LOOK[k][1] for k, _ in CARDS] + [GOLD]), "#endif", ""]
    open(at("src/gen/cards.h"), "w", newline="\n").write("\n".join(o))


main()
