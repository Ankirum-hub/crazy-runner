"""Paints the livery textures: python livery.py [name ...] -> src/gen/livery_<name>.png (512x512, cut out).

Layout in pixels, used by tools/livery_parts.py too: both sides of the car (the text must read on both), bonnet seen
from the front, roof and boot lid seen from behind. Windows are never covered."""
import os, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
SIZE = 512
AREA = dict(right=(0, 0, 512, 112), left=(0, 112, 512, 112), bonnet=(0, 224, 256, 176), roof=(256, 224, 176, 176), boot=(0, 400, 256, 112))
WHEELS = (108, 404)  # middle of the wheels on the sides; a tyre hides about 41 px around, from 23 px below the top
TILT = dict(kurumi=-4, koharu=5, shiori=0, lune=4, momoka=-5)


def slab(x, w, h, lean, col, y=0):
    return f'<path d="M{x + lean},{y} h{w} l{-lean},{h} h{-w} Z" fill="{col}"/>'


def words(s, x, y, size, col, edge, w, anchor="middle", font="Arial Black", extra=""):
    return f'<text x="{x}" y="{y}" font-family="{font}" font-size="{size}" font-style="italic" text-anchor="{anchor}" fill="{col}" stroke="{edge}" stroke-width="{w}" paint-order="stroke" stroke-linejoin="round" {extra}>{s}</text>'


def fit(name, width, size):
    return min(size, width / (len(name) * .80))


def chequer(x, y, n, m, s, col, lean=0):
    return "".join(f'<path d="M{x + i * s - j * lean},{y + j * s} h{s} l{-lean},{s} h{-s} Z" fill="{col}"/>' for i in range(n) for j in range(m) if (i + j) % 2)


# one small sign per girl, 20 px wide around 0,0
SIGN = dict(
    kurumi='<path d="M0,8 C-14,-2 -8,-11 0,-4 C8,-11 14,-2 0,8 Z"/>',
    koharu='<path d="M0,-10 L3,-3 L10,-3 L4.5,1.5 L6.5,9 L0,4.5 L-6.5,9 L-4.5,1.5 L-10,-3 L-3,-3 Z"/>',
    shiori='<path d="M0,-10 V10 M-8.7,-5 L8.7,5 M-8.7,5 L8.7,-5 M-3,-8 L0,-5 L3,-8 M-3,8 L0,5 L3,8" fill="none" stroke-width="2.4" stroke-linecap="round"/>',
    lune='<path d="M4,-9 A9.5,9.5 0 1 0 8,6 A8,8 0 0 1 4,-9 Z"/>',
    momoka="".join(f'<ellipse cx="0" cy="-5.6" rx="3.8" ry="4.8" transform="rotate({a})"/>' for a in range(0, 360, 72)) + '<circle r="2.4" fill="#ffd84e"/>')


def signs(key, spots, col, a=1.0):
    """spots: (x, y, size, turn)"""
    return f'<g fill="{col}" stroke="{col}" stroke-width="0" opacity="{a}">' + "".join(f'<g transform="translate({x} {y}) rotate({r}) scale({k})">{SIGN[key]}</g>' for x, y, k, r in spots) + "</g>"


def art(key):
    import girls
    g = girls.GIRLS[key]
    a, b, c = g["col"]
    ink, lune = girls.INK, key == "lune"
    bust = lambda k, x, y, tilt=None: f'<g transform="translate({x} {y}) scale({k})">{girls.bust(key, TILT[key] if tilt is None else tilt)}</g>'

    def side(q):
        """q = 1: nose of the car to the right; -1: to the left. She sits on the door with her name before her, clear of the wheels"""
        X = lambda x: x if q > 0 else 512 - x
        s = f'<g transform="translate({0 if q > 0 else 512} 0) scale({q} 1)">'
        s += slab(-30, 172, 112, 44, a) + slab(142, 12, 112, 44, c) + slab(158, 206, 112, 44, b) + slab(368, 9, 112, 44, c) + slab(384, 22, 112, 44, a) + slab(414, 5, 112, 44, c)
        s += chequer(38, 0, 9, 4, 9, c, 3.5) + "</g>"
        s += signs(key, [(X(258), 13, .8, 10), (X(350), 62, .8, -12), (X(158), 66, .7, 12), (X(470), 14, .8, 8), (X(496), 30, .55, -8)], c, .95)
        s += bust(.37 if not lune else .345, X(208), 36 if not lune else 35)
        size = fit(g["name"], 118, 32)
        return s + words(g["name"], X(307), 44, size, "#ffffff", ink, 6.5) + words(g["tag"], X(303), 62, 12.5, c, ink, 4)

    def bonnet():
        s = slab(-40, 116, 176, 64, a) + slab(84, 12, 176, 64, c) + slab(104, 120, 176, 64, b) + slab(232, 10, 176, 64, a)
        s += chequer(196, 0, 8, 4, 12, c, 4) + signs(key, [(40, 34, 1.3, -12), (226, 92, 1.2, 14), (34, 112, .9, 10)], c)
        return s + bust(.60 if not lune else .53, 128, 74 if not lune else 78) + words(g["name"], 128, 167, fit(g["name"], 168, 34), "#ffffff", ink, 8)

    def roof():
        s = f'<circle cx="88" cy="84" r="80" fill="{b}"/><circle cx="88" cy="84" r="73" fill="none" stroke="{c}" stroke-width="4"/>' + signs(key, [(20, 20, 1, -10), (156, 20, 1, 10)], a)
        return s + bust(.55 if not lune else .47, 88, 76 if not lune else 92) + words(g["name"], 88, 164, fit(g["name"], 150, 30), a, "#ffffff", 7)

    def boot():
        """what the player sees the whole time: big eyes, few details"""
        s = slab(-10, 112, 112, 30, a) + slab(110, 9, 112, 30, c) + slab(126, 150, 112, 30, b)
        s += signs(key, [(236, 22, 1, 10), (152, 98, .8, -10)], c) + bust(.60 if not lune else .54, 84, 54 if not lune else 60)
        return s + words(g["name"], 190, 60, fit(g["name"], 106, 32), "#ffffff", ink, 6) + words(g["tag"], 190, 81, 12, c, ink, 4)
    return sheet(dict(right=side(1), left=side(-1), bonnet=bonnet(), roof=roof(), boot=boot()))


def sheet(draw):
    s = ""
    for n, (x, y, w, h) in AREA.items():
        s += f'<svg x="{x}" y="{y}" width="{w}" height="{h}" viewBox="0 0 {w} {h}" overflow="hidden">{draw[n]}</svg>'
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE}" height="{SIZE}">{s}</svg>'


if __name__ == "__main__":
    from concurrent.futures import ThreadPoolExecutor
    import girls, race, render

    def one(k):
        out = os.path.join(HERE, "..", "..", "src", "gen", f"livery_{k}.png")
        render.png(race.art(k) if k in race.TEAMS else art(k), SIZE, SIZE, out)
        print(out)
    with ThreadPoolExecutor(4) as pool:
        list(pool.map(one, sys.argv[1:] or [*girls.GIRLS, *race.TEAMS]))
