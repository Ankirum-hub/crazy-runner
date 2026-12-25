"""Paints the livery textures: python livery.py [name ...] -> src/gen/livery_<name>.png (512x512, cut out).

Layout in pixels, used by tools/livery_parts.py too: both sides of the car (the text must read on both), bonnet seen
from the front, roof and rear window seen from behind, and a square portrait for the garage."""
import os, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
SIZE = 512
AREA = dict(right=(0, 0, 512, 96), left=(0, 96, 512, 96), bonnet=(0, 192, 256, 192), roof=(256, 192, 256, 192), rear=(0, 384, 256, 80), icon=(384, 384, 128, 128))
TILT = dict(kurumi=-4, hinata=5, shiori=0, lune=4, momoka=-5)
TOP = dict(kurumi=-112, hinata=-112, shiori=-108, lune=-190, momoka=-128)  # top of the drawing


def slab(x, w, h, lean, col, y=0):
    return f'<path d="M{x + lean},{y} h{w} l{-lean},{h} h{-w} Z" fill="{col}"/>'


def words(s, x, y, size, col, edge, w, anchor="middle", font="Arial Black", extra=""):
    return f'<text x="{x}" y="{y}" font-family="{font}" font-size="{size}" font-style="italic" text-anchor="{anchor}" fill="{col}" stroke="{edge}" stroke-width="{w}" paint-order="stroke" stroke-linejoin="round" {extra}>{s}</text>'


def fit(name, width, size):
    return min(size, width / (len(name) * .80))


def chequer(x, y, n, m, s, col, lean=0):
    return "".join(f'<path d="M{x + i * s - j * lean},{y + j * s} h{s} l{-lean},{s} h{-s} Z" fill="{col}"/>' for i in range(n) for j in range(m) if (i + j) % 2)


def art(key):
    import girls
    g = girls.GIRLS[key]
    a, b, c = g["col"]
    ink = girls.INK
    bust = lambda k, x, y, tilt=None: f'<g transform="translate({x} {y}) scale({k})">{girls.bust(key, TILT[key] if tilt is None else tilt)}</g>'

    def side(q):
        """q = 1: nose of the car to the right; -1: to the left. The wheels cut the picture near x = 108 and x = 404."""
        X = lambda x: x if q > 0 else 512 - x
        flow = f'<g transform="translate({0 if q > 0 else 512} 0) scale({q} 1)">'
        s = flow + slab(-20, 120, 96, 40, a) + slab(112, 14, 96, 40, c) + slab(138, 170, 96, 40, b) + slab(318, 10, 96, 40, a) + slab(336, 5, 96, 40, c)
        s += chequer(34, 0, 9, 4, 9, c, 3.75) + slab(438, 26, 96, 40, a) + slab(472, 8, 96, 40, c) + "</g>"
        k = .385 if key != "lune" else .37
        s += bust(k, X(206), 44)
        size = fit(g["name"], 134, 36)
        s += words(g["name"], X(341), 33, size, "#ffffff", ink, 7) + words(g["tag"], X(318), 53, 13.5, c, ink, 4.5)
        return s

    def bonnet():
        s = slab(-30, 110, 192, 70, a) + slab(96, 14, 192, 70, c) + slab(124, 90, 192, 70, b) + slab(228, 10, 192, 70, a)
        s += chequer(196, 0, 8, 5, 12, c, 4)
        return s + bust(.80 if key != "lune" else .66, 128, 98 if key != "lune" else 122) + words(g["name"], 128, 180, fit(g["name"], 190, 40), "#ffffff", ink, 8)

    def roof():
        s = f'<circle cx="128" cy="96" r="92" fill="{b}"/><circle cx="128" cy="96" r="84" fill="none" stroke="{c}" stroke-width="5"/>'
        return s + bust(.74 if key != "lune" else .62, 128, 92 if key != "lune" else 118) + words(g["name"], 128, 178, fit(g["name"], 180, 36), a, "#ffffff", 7)

    def rear():
        """what the player sees the whole time: big eyes, few details"""
        s = slab(-10, 90, 80, 24, a) + slab(90, 8, 80, 24, c) + slab(160, 110, 80, 24, b)
        s += bust(.52, 78, 38 if key != "lune" else 33)
        return s + words(g["name"], 188, 42, fit(g["name"], 112, 34), "#ffffff", ink, 6) + words(g["tag"], 188, 62, 13, c, ink, 4)

    def icon():
        return f'<rect width="128" height="128" fill="{b}"/>' + slab(20, 70, 128, 50, a) + bust(.56 if key != "lune" else .46, 64, 70 if key != "lune" else 86)
    draw = dict(right=side(1), left=side(-1), bonnet=bonnet(), roof=roof(), rear=rear(), icon=icon())
    s = ""
    for n, (x, y, w, h) in AREA.items():
        s += f'<svg x="{x}" y="{y}" width="{w}" height="{h}" viewBox="0 0 {w} {h}" overflow="hidden">{draw[n]}</svg>'
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE}" height="{SIZE}">{s}</svg>'


if __name__ == "__main__":
    import girls, render
    for k in sys.argv[1:] or girls.GIRLS:
        out = os.path.join(HERE, "..", "..", "src", "gen", f"livery_{k}.png")
        render.png(art(k), SIZE, SIZE, out)
        print(out)
