"""The two racing liveries. Invented brands: KARUSAMUI makes air conditioners, RAMENBORO makes ramen. The whole car also
takes the colour of the team (LIVERIES in src/core/cars.c), so the drawings are cut out on it."""
import math
from livery import sheet, words, slab

BLUE, NAVY, ICE = "#0c5cc4", "#0a2a78", "#8fdcff"
RED, INK, CREAM, YOLK, PINK = "#d8202c", "#1d1826", "#fffaf0", "#ffb52e", "#ff6f9c"


def plain(s, x, y, size, col, font="Arial Black", anchor="middle", w=None, extra=""):
    fit = f'textLength="{w}" lengthAdjust="spacingAndGlyphs"' if w else ""
    return f'<text x="{x}" y="{y}" font-family="{font}" font-size="{size}" text-anchor="{anchor}" fill="{col}" {fit} {extra}>{s}</text>'


def disc(x, y, r, n, ring):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{ring}"/><circle cx="{x}" cy="{y}" r="{r * .88}" fill="#fff"/>' + plain(n, x, y + r * .42, r * 1.18, INK, extra='letter-spacing="-1"')


# ---- KARUSAMUI: three gusts of cold air ending in curls
def gust(x, y, k, col, q=1):
    p = "M0,0 H60 C78,0 78,-20 63,-20 C53,-20 53,-8 62,-8 M-14,10 H84 C104,10 104,32 87,32 C76,32 76,19 86,19 M8,20 H50 C64,20 64,36 52,36 C45,36 45,28 51,28"
    return f'<path transform="translate({x} {y}) scale({k * q} {k})" d="{p}" fill="none" stroke="{col}" stroke-width="6" stroke-linecap="round"/>'


def karu():
    def side(q):
        X = lambda x: x if q > 0 else 512 - x
        s = f'<rect width="512" height="112" fill="{BLUE}"/><g transform="translate({0 if q > 0 else 512} 0) scale({q} 1)">'
        s += '<path d="M0,63 H150 C230,63 300,60 512,40 V56 C300,72 230,74 150,74 H0 Z" fill="#fff"/>' + f'<path d="M0,78 H150 C230,78 300,76 512,60 V66 C300,81 230,83 150,83 H0 Z" fill="{ICE}"/>'
        s += '<path d="M200,0 L197,72 M343,0 L340,68" stroke="#0a2a78" stroke-width="1.6"/></g>'
        s += words("KARUSAMUI", X(262), 48, 34, "#ffffff", NAVY, 3, extra='textLength="196" lengthAdjust="spacingAndGlyphs"')
        s += gust(X(26) if q > 0 else X(26), 24, .42, "#fff", q) + plain("COOL AIR", X(107), 15, 12, "#fff") + disc(X(462), 20, 17, "8", NAVY)
        return s + plain("NEKO OIL", X(405), 16, 11, ICE)

    def bonnet():
        s = '<path d="M0,176 L0,150 C70,120 186,120 256,150 V176 Z" fill="#fff"/>' + f'<path d="M0,142 C70,112 186,112 256,142 V134 C186,104 70,104 0,134 Z" fill="{ICE}"/>'
        return s + gust(94, 34, .8, "#fff") + words("KARUSAMUI", 128, 101, 30, "#ffffff", NAVY, 3, extra='textLength="164" lengthAdjust="spacingAndGlyphs"') + plain("COOL AIR FOR HOT CARS", 128, 156, 12, NAVY, w=130)

    def roof():
        return f'<path d="M0,0 H176 V30 H0 Z" fill="#fff"/><path d="M0,36 H176 V42 H0 Z" fill="{ICE}"/>' + plain("KARUSAMUI", 88, 22, 20, BLUE, w=140) + disc(88, 106, 54, "8", NAVY)

    def boot():
        return '<path d="M0,72 H256 V94 H0 Z" fill="#fff"/>' + words("KARUSAMUI", 128, 56, 40, "#ffffff", NAVY, 3, extra='textLength="214" lengthAdjust="spacingAndGlyphs"') + plain("COOL AIR", 128, 89, 16, BLUE)
    return sheet(dict(right=side(1), left=side(-1), bonnet=bonnet(), roof=roof(), boot=boot()))


# ---- RAMENBORO: a steaming bowl, a fish cake with its pink swirl, noodle waves and the square spiral that runs round ramen bowls
def key_band(x0, x1, y, h, col):
    k = h / 10
    one = "M0,10 V1 H9 V8 H3 V4.5 H6"
    return "".join(f'<path transform="translate({x0 + i * 12 * k} {y}) scale({k})" d="{one}" fill="none" stroke="{col}" stroke-width="1.5"/>' for i in range(int((x1 - x0) / (12 * k))))


def cake(x, y, r):
    """narutomaki"""
    pts = [(x + r * math.cos(a) * (1 if i % 2 else .86), y + r * math.sin(a) * (1 if i % 2 else .86)) for i, a in enumerate(math.pi * j / 12 for j in range(24))]
    s = '<path d="M' + " L".join(f"{a:.1f},{b:.1f}" for a, b in pts) + f' Z" fill="#fff" stroke="{INK}" stroke-width="{r * .09:.1f}" stroke-linejoin="round"/>'
    sp = " L".join(f"{x + r * .60 * t * math.cos(t * 11):.1f},{y + r * .60 * t * math.sin(t * 11):.1f}" for t in (j / 40 for j in range(4, 41)))
    return s + f'<path d="M{sp}" fill="none" stroke="{PINK}" stroke-width="{r * .17:.1f}" stroke-linecap="round"/>'


def bowl(x, y, k):
    s = "".join(f'<path d="M{a},-34 c-9,-9 9,-15 0,-26" fill="none" stroke="#c9c2d6" stroke-width="5" stroke-linecap="round"/>' for a in (-20, 2, 24))
    s += f'<path d="M34,-52 L-6,-12 M46,-46 L4,-10" stroke="{INK}" stroke-width="4.5" stroke-linecap="round"/><ellipse cx="0" cy="-12" rx="50" ry="15" fill="{YOLK}" stroke="{INK}" stroke-width="4"/>'
    s += "".join(f'<path d="M{a},-14 q8,-9 16,0 t16,0" fill="none" stroke="#fff3c4" stroke-width="4"/>' for a in (-42, -14, 10)) + cake(-14, -17, 11)
    s += f'<path d="M-52,-10 C-50,26 -30,36 -22,38 H22 C30,36 50,26 52,-10 C34,8 -34,8 -52,-10 Z" fill="{RED}" stroke="{INK}" stroke-width="4" stroke-linejoin="round"/>' + key_band(-27, 30, 11, 11, "#fff")
    return f'<g transform="translate({x} {y}) scale({k})">{s}</g>'


def name(x, y, size, w, col=INK):
    return plain("RAMENBORO", x, y, size, col, font="Rockwell Extra Bold, Rockwell, Georgia", w=w)


def waves(w, y, h, n, col):
    """a sheet of noodles hanging from the top: round ends"""
    s, d = f"M0,0 V{y}", w / n
    for i in range(n):
        s += f" q{d / 2},{h if i % 2 == 0 else -h} {d},0"
    return f'<path d="{s} V0 Z" fill="{col}"/>'


def maru():
    def side(q):
        X = lambda x: x if q > 0 else 512 - x
        s = f'<rect width="512" height="112" fill="{CREAM}"/><g transform="translate({0 if q > 0 else 512} 0) scale({q} 1)">'
        s += f'<path d="M0,0 H172 C150,18 176,34 156,50 C140,64 166,80 146,112 H0 Z" fill="{RED}"/><path d="M182,0 C160,18 186,34 166,50 C150,64 176,80 156,112" fill="none" stroke="{YOLK}" stroke-width="5"/>'
        s += f'<path d="M512,0 H446 C462,12 440,24 456,40 V112 H512 Z" fill="{RED}"/><path d="M200,0 L197,112 M343,0 L340,112" stroke="#b9b2c4" stroke-width="1.6"/></g>'
        s += f'<g transform="translate(0 66)"><rect width="512" height="46" fill="{RED}"/><rect y="2" width="512" height="1.6" fill="{CREAM}"/>' + key_band(2, 512, 6, 9, CREAM) + "</g>"
        s += name(X(286), 38, 35, 176) + plain("RAMEN RACING", X(286), 56, 14, RED, w=130)
        return s + cake(X(34), 20, 16) + plain("EXTRA NOODLES", X(108), 15, 10.5, CREAM) + plain("88", X(478), 26, 26, CREAM) + plain("HOT!", X(410), 16, 13, RED)

    def bonnet():
        s = f'<path d="M0,176 V0 H60 C34,40 74,74 48,112 C36,136 52,156 44,176 Z M256,176 V0 H196 C222,40 182,74 208,112 C220,136 204,156 212,176 Z" fill="{RED}"/>'
        s = f'<rect width="256" height="176" fill="{CREAM}"/>' + s + '<path d="M66,0 C40,40 80,74 54,112 C42,136 58,156 50,176 M190,0 C216,40 176,74 202,112 C214,136 198,156 206,176" fill="none" stroke="#ffb52e" stroke-width="5"/>'
        return s + bowl(128, 72, 1.0) + name(128, 142, 34, 146) + plain("RAMEN RACING", 128, 160, 14, RED, w=116)

    def roof():
        return f'<rect width="176" height="176" fill="{CREAM}"/>' + waves(176, 30, 16, 6, RED) + cake(88, 98, 42) + plain("88", 88, 172, 30, RED)

    def boot():
        return f'<rect width="256" height="112" fill="{CREAM}"/><rect y="86" width="256" height="26" fill="{RED}"/>' + key_band(2, 256, 92, 13, CREAM) + bowl(56, 50, .62) + name(164, 52, 34, 142) + plain("RAMEN RACING", 164, 72, 14, RED, w=116)
    return sheet(dict(right=side(1), left=side(-1), bonnet=bonnet(), roof=roof(), boot=boot()))


TEAMS = dict(karusamui=karu, ramenboro=maru)


def art(key):
    return TEAMS[key]()
