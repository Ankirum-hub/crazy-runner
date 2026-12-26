# From the pictures Sacha made (art/*_source.png, art/icon_1024.png) to those the game uses. Needs pillow.
#   art/logo.png: the title with a dark outline, cut out; art/promo.png: the promotional picture with the title; the 48 x 48 icon.
import os
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
INK = (14, 12, 30)
src = Image.open("art/logo_source.png").convert("RGBA")
flat = Image.alpha_composite(Image.new("RGBA", src.size, (0, 0, 0, 255)), src).convert("RGB")
r, g, b = flat.split()
top = ImageChops.lighter(ImageChops.lighter(r, g), b)
letters = top.point(lambda v: max(0, min(255, (v - 70) * 255 // 110)))  # everything brighter than the halo


def grow(m, radius):  # a round outline: grown in small steps, at half size for speed
    s = m.resize((m.width // 2, m.height // 2), Image.LANCZOS)
    for k in range(radius // 2):
        s = s.filter(ImageFilter.MaxFilter(3)) if k % 3 else s.filter(ImageFilter.GaussianBlur(1.2)).point(lambda v: min(255, v * 3))
    return s.resize(m.size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(1.5)).point(lambda v: max(0, min(255, (v - 90) * 4)))


pad = Image.new("L", (src.width + 120, src.height), 0)
pad.paste(letters, (60, 0))
roomy = Image.new("L", (pad.width + 480, pad.height + 480), 0)  # gaps between the letters are filled, so that nothing shows through
roomy.paste(pad, (240, 240))
small = roomy.resize((roomy.width // 8, roomy.height // 8), Image.LANCZOS).filter(ImageFilter.MaxFilter(17)).filter(ImageFilter.MinFilter(19))
filled = small.resize(roomy.size, Image.BICUBIC).crop((240, 240, 240 + pad.width, 240 + pad.height))
line = grow(ImageChops.lighter(pad, filled), 34)
logo = Image.new("RGBA", pad.size, INK + (0,))
logo.putalpha(line)
face = Image.new("RGB", pad.size, INK)
face.paste(flat, (60, 0))
logo = Image.composite(Image.merge("RGBA", face.split() + (Image.new("L", pad.size, 255),)), logo, pad)
logo = logo.crop(logo.getchannel("A").getbbox())
w, h = logo.size
box = Image.new("RGBA", (w, max(h, round(w / 2))), INK + (0,))  # twice as wide as high, like the picture on the 3D banner
box.paste(logo, (0, (box.height - h) // 2))
box.resize((1024, round(1024 * box.height / w)), Image.LANCZOS).save("art/logo.png")

promo = Image.open("art/promo_source.png").convert("RGBA")

# the badge of the car on its grille, red as in the game, drawn 4 times larger and laid along the slope of the bonnet
BADGE, SLOPE, LEAN = (1117, 718), -.075, .22
big = Image.new("L", (800, 400), 0)
ImageDraw.Draw(big).text((400, 200), "ANKI", 255, ImageFont.truetype("C:/Windows/Fonts/NotoSans-BoldItalic.ttf", 185), "mm", stroke_width=3)
big = big.transform(big.size, Image.AFFINE, (1, LEAN * .3, -200 * LEAN * .3, -SLOPE, 1, 400 * SLOPE), Image.BICUBIC)


def lay(mask, colour):
    m = mask.resize((200, 100), Image.LANCZOS)
    promo.paste(colour, (BADGE[0] - 100, BADGE[1] - 50), m)


lay(big.filter(ImageFilter.MaxFilter(25)).filter(ImageFilter.GaussianBlur(3)), (10, 9, 20))
lay(big, (226, 38, 44))
s = logo.resize((640, round(640 * h / w)), Image.LANCZOS)
promo.alpha_composite(s, (44, 44))
promo.convert("RGB").save("art/promo.png")

icon = Image.open("art/icon_1024.png").convert("RGB").resize((48, 48), Image.LANCZOS).filter(ImageFilter.UnsharpMask(.6, 60, 0))
icon.save("src/platform/n3ds/icon.png")
print("logo", box.size, "content", logo.size)
