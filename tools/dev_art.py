"""The pictures of the version for testing (build.sh dev): DEV in red, aslant, over the logo, the icon and the banner.
Needs pillow. Run it again when art/logo.png, intro_fx.png, icon.png or banner.png changes. Output: src/platform/n3ds/gfx_dev"""
import os
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
N = os.path.join(ROOT, "src/platform/n3ds")
INK, RED, WHITE = (18, 10, 30), (255, 32, 44), (255, 255, 255)
S = 200  # height of a letter; they are drawn here, so that no font is needed


def wider(mask, by):
    for _ in range(round(S * by / 4)):
        mask = mask.filter(ImageFilter.MaxFilter(9))
    return mask.filter(ImageFilter.GaussianBlur(4)).point(lambda v: 255 if v > 127 else 0)


def dev(w, h, white, ink, angle=14):
    """The word in a box of w x h; white, ink: width of the two outlines, in parts of the height of a letter."""
    letters = Image.new("L", (1100, 700), 0)
    draw = ImageDraw.Draw(letters)
    t, e, v = 58, 178, 326  # thickness; where E and V begin

    def shape(points, fill=255):
        draw.polygon([(260 + x + (S - y) * 0.2, 250 + y) for x, y in points], fill=fill)

    shape([(0, 0), (100, 0), (150, 45), (150, 155), (100, 200), (0, 200)])
    shape([(t, 46), (82, 46), (94, 60), (94, 140), (82, 154), (t, 154)], 0)
    shape([(e, 0), (e + 130, 0), (e + 130, 46), (e + t, 46), (e + t, 77), (e + 116, 77), (e + 116, 121), (e + t, 121), (e + t, 154), (e + 130, 154), (e + 130, 200), (e, 200)])
    shape([(v, 0), (v + 60, 0), (v + 88, 120), (v + 116, 0), (v + 176, 0), (v + 120, 200), (v + 56, 200)])
    out = Image.new("RGBA", letters.size, INK + (0,))
    out.paste(INK + (255,), (0, 0), wider(letters, white + ink))
    if white:
        out.paste(WHITE + (255,), (0, 0), wider(letters, white))
    out.paste(RED + (255,), (0, 0), letters)
    out = out.rotate(angle, Image.BICUBIC, expand=True)
    out = out.crop(out.getchannel("A").getbbox())
    k = min(w / out.width, h / out.height)
    out = out.convert("RGBa").resize((round(out.width * k), round(out.height * k)), Image.LANCZOS).convert("RGBA")
    box = Image.new("RGBA", (w, h), INK + (0,))
    box.paste(out, ((w - out.width) // 2, (h - out.height) // 2))
    return box


def over(name, to, box, *outline):
    im = Image.open(os.path.join(N, name))
    full = im.convert("RGBA")
    full.alpha_composite(dev(box[2] - box[0], box[3] - box[1], *outline), box[:2])
    full.convert(im.mode).save(os.path.join(N, "gfx_dev", to), optimize=True)


fx = Image.open(os.path.join(ROOT, "src/gen/intro_fx.png")).convert("RGBA")
assert fx.crop((336, 130, 512, 256)).getchannel("A").getbbox() is None, "the place of DEV is taken: see paint_logo in intro_view.h"
fx.paste(dev(168, 120, 0.10, 0.10), (340, 132))  # seen at about a third of this
fx.save(os.path.join(N, "gfx_dev/intro_fx.png"), optimize=True)
over("icon.png", "icon.png", (12, 21, 48, 48), 0.08, 0.10)
over("cia/banner.png", "banner.png", (98, 44, 148, 80), 0.10, 0.12)
