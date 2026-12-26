# From the pictures Sacha made (art/*_source.png, art/icon_1024.png) to those the game uses. Needs pillow.
#   art/logo.png: the title with a dark outline, cut out; art/promo.png: the promotional picture with the title; the 48 x 48 icon.
import os
from PIL import Image, ImageChops, ImageDraw, ImageFilter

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
s = logo.resize((640, round(640 * h / w)), Image.LANCZOS)
promo.alpha_composite(s, (44, 44))
promo.convert("RGB").save("art/promo.png")

icon = Image.open("art/icon_1024.png").convert("RGB").resize((48, 48), Image.LANCZOS).filter(ImageFilter.UnsharpMask(.6, 60, 0))
icon.save("src/platform/n3ds/icon.png")
print("logo", box.size, "content", logo.size)


# ---- for the 3D banner: Hinata, mount Fuji and the cherry trees cut out of the promotional picture, in one 256 x 256 sheet (see tools/banner3d.py)
def banner_art():
    p = Image.open("art/promo_source.png").convert("RGB")
    W, H = p.size
    r, g, b = p.split()
    AND, OR = ImageChops.darker, ImageChops.lighter

    def over(im, t):
        return im.point(lambda v: 255 if v > t else 0)

    def zone(*pts):
        m = Image.new("L", (W, H), 0)
        ImageDraw.Draw(m).polygon(pts, fill=255)
        return m

    warm, bright = over(ImageChops.subtract(r, b.point(lambda v: v // 2)), 42), over(OR(r, g), 95)
    hair = AND(over(ImageChops.subtract(r, b), 45), over(r, 70))
    head = zone((880, 30), (1030, 10), (1180, 40), (1210, 120), (1180, 250), (1140, 400), (1000, 360), (890, 240), (850, 130))
    body = zone((664, 500), (690, 470), (715, 425), (760, 378), (800, 362), (850, 372), (900, 385), (950, 400), (985, 370), (1010, 360), (1190, 400),
                (1215, 440), (1290, 480), (1335, 498), (1290, 512), (1245, 545), (1205, 565), (1120, 565), (1040, 560), (920, 508), (664, 508))
    m = AND(OR(OR(warm, bright), head), zone((661, 0), (W, 0), (W, 395), (661, 395)))
    m = OR(m, OR(body, AND(hair, zone((1100, 395), (W, 395), (W, 412), (1440, 412), (1375, 480), (1345, 500), (1100, 500)))))
    m = m.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.MedianFilter(3))
    ImageDraw.floodfill(m, (1000, 200), 128)  # only what hangs together with the face
    m = m.point(lambda v: 255 if v == 128 else 0)
    pink = AND(AND(over(r, 120), over(b, 95)), over(ImageChops.subtract(b, g), 12))
    tree = AND(pink, zone((1225, 600), (1290, 505), (1390, 435), (1480, 400), (W, 395), (W, 556), (1225, 586)))
    tree = tree.filter(ImageFilter.MaxFilter(7)).filter(ImageFilter.MinFilter(5)).filter(ImageFilter.MedianFilter(5))
    sheet = Image.new("RGBA", (256, 256), (18, 16, 85, 0))

    def put(mask, crop, at, size):
        c = p.crop(crop).resize(size, Image.LANCZOS)
        a = (mask.crop(crop).resize(size, Image.BOX).point(lambda v: 255 if v > 100 else 0)) if mask else Image.new("L", size, 255)
        c.putalpha(a)
        sheet.paste(c, at)

    put(m, (660, 0, 1536, 568), (0, 0), (256, 166))
    put(None, (212, 398, 552, 548), (0, 170), (150, 66))
    fade = Image.new("L", (150, 66), 0)  # its right and top edges melt into the sky
    fade.putdata([min(255, (149 - x) * 7, y * 30) for y in range(66) for x in range(150)])
    fuji = sheet.crop((0, 170, 150, 236)).convert("RGB")
    sheet.paste(Image.composite(fuji, Image.new("RGB", fuji.size, (18, 16, 85)), fade), (0, 170))
    put(tree, (1226, 400, 1536, 580), (154, 170), (102, 54))
    sheet.save("art/banner_art.png")
    glow = Image.new("RGBA", (32, 32), (255, 226, 130, 0))
    glow.putdata([(255, 232, 150, round(255 * max(0, 1 - ((x - 15.5) ** 2 + (y - 15.5) ** 2) ** .5 / 15.5) ** 1.7)) for y in range(32) for x in range(32)])
    glow.save("art/banner_glow.png")


banner_art()
