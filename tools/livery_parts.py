"""Where a livery goes on a car: copies the painted faces of a player's car (sides, bonnet, roof, rear window) into a
second model, <CAR>_ART, that takes its picture from the livery texture. The game draws it just over the body, so the
paint shows wherever the livery is cut out. Called by build_models.py."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "liveries"))
from livery import AREA, SIZE

SIDE_PX = 115.0  # pixels per metre: the 4.4 m of the Horizon 31 fill the picture
LIFT = .004      # metres over the paint, so the two never flicker


def zone(cell, n):
    if cell.startswith(("SIDE_", "CAB_")):
        return ("right" if n[0] > 0 else "left") if abs(n[0]) > .3 else None
    if cell == "PLAIN":
        return "deck" if n[1] > .8 else None
    return {"CABBACK": "rear", "BONNET": "bonnet", "ROOF": "roof", "GLASS_REAR": "rear"}.get(cell)


def take(m, cell, n, corners):
    """corners: (position, normal, shading) of one face, in drawing order"""
    z = zone(cell, n)
    if z:
        m.art.append((z, [(tuple(p), tuple(q), cap) for p, q, cap in corners]))


def build(m, art):
    """fills the empty model `art` from the faces taken from m"""
    flat = dict(right=lambda p: (p[2], -p[1]), left=lambda p: (-p[2], -p[1]), bonnet=lambda p: (-p[0], p[2]), roof=lambda p: (p[0], -p[2]), rear=lambda p: (p[0], -p[1]))
    deck = [(z, c) for z, c in m.art if z == "deck"]
    m.art = [q for q in m.art if q[0] != "deck"]
    if not any(z == "roof" for z, _ in m.art):  # open car: the boot takes the picture of the rear window
        m.art += [("rear", c) for _, c in deck if all(p[2] < -1.1 and p[1] > .7 for p, _, _ in c)]
        flat["rear"] = lambda p: (p[0], -p[2])
    box = {}
    for z, c in m.art:
        for p, _, _ in c:
            a, b = flat[z](p)
            q = box.setdefault(z, [a, b, a, b])
            q[:] = [min(q[0], a), min(q[1], b), max(q[2], a), max(q[3], b)]
    for z, c in m.art:
        x, y, w, h = AREA[z]
        a0, b0, a1, b1 = box[z]
        if z in ("right", "left"):  # one scale for all cars; short cars lose the ends of the picture
            k = min(SIDE_PX, (w - 2) / (a1 - a0))
            k = max(k, (h - 6) / (b1 - b0)) if (a1 - a0) * (h - 6) / (b1 - b0) <= w - 2 else k
        else:                       # as large as the picture allows without leaving a bare border
            k = min((w - 2) / (a1 - a0), (h - 2) / (b1 - b0))
        ids = []
        for p, n, cap in c:
            a, b = flat[z](p)
            u = x + w / 2 + (a - (a0 + a1) / 2) * k
            v = y + 2 + (b - b0) * k if z in ("right", "left") else y + h / 2 + (b - (b0 + b1) / 2) * k
            u, v = min(x + w - 1, max(x + 1, u)), min(y + h - 1, max(y + 1, v))
            q = tuple(p[i] + n[i] * LIFT for i in range(3))
            ids.append(art.vert(q, n, cap, (255, 255, 255, 255), (round(u * 2048 / SIZE), round(v * 2048 / SIZE))))
        for i in range(1, len(ids) - 1):
            art.i += [ids[0], ids[i], ids[i + 1]]
