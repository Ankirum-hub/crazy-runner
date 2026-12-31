"""Where a livery goes on a car: copies the painted faces of a player's car (sides, bonnet, roof, boot lid; never the
windows) into a second model, <CAR>_ART, that takes its picture from the livery texture. The game draws it just over the
body, so the paint shows wherever the livery is cut out. Called by build_models.py."""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "liveries"))
from livery import AREA, SIZE, WHEELS

LIFT = .004      # metres over the paint, so the two never flicker
AXLES = dict(HORIZON=(-1.30, 1.32), CAR_MINIMO=(-1.02, .98), CAR_R12=(-1.28, 1.33), CAR_P520=(-1.20, 1.22), CAR_BITE=(-1.14, 1.13),
             CAR_MATATA=(-1.13, 1.15), CAR_H32=(-1.30, 1.31), CAR_H33=(-1.36, 1.36),
             CAR_H34=(-1.33, 1.33), CAR_RAVEN=(-1.13, 1.13), CAR_B119=(-1.13, 1.13), CAR_LADY=(-1.17, 1.15), CAR_PESTO=(-1.27, 1.29), CAR_E112=(-1.27, 1.28), CAR_DORITO=(-1.21, 1.22), CAR_SPACE=(-1.05, 1.14), CAR_GTO=(-1.16, 1.17), CAR_GT45=(-1.22, 1.23), CAR_COACH=(-1.2, 1.25), CAR_B53=(-1.18, 1.26), CAR_SOUL=(-1.42, 1.44), CAR_XNS=(-1.3, 1.23),
             CAR_T86=(-1.18, 1.19), CAR_CAPY=(-.94, .96), CAR_COP=(-1.24, 1.26))  # rear and front, as in CAR_LOOK (view.c)


def zone(cell, n):
    if cell.startswith(("SIDE_", "CAB_")):
        return ("right" if n[0] > 0 else "left") if abs(n[0]) > .3 else None
    if cell == "PLAIN":
        return "boot" if n[1] > .8 else None
    return {"BONNET": "bonnet", "ROOF": "roof"}.get(cell)


def take(m, cell, n, corners):
    """corners: (position, normal, shading) of one face, in drawing order"""
    z = zone(cell, n)
    if z == "roof" and min(p[1] for p, _, _ in corners) < 1.1:
        return  # window pillars
    if z:
        m.art.append((z, [(tuple(p), tuple(q), cap) for p, q, cap in corners]))


def build(m, art):
    """fills the empty model `art` from the faces taken from m"""
    flat = dict(right=lambda p: (p[2], -p[1]), left=lambda p: (-p[2], -p[1]), bonnet=lambda p: (-p[0], p[2]), roof=lambda p: (p[0], -p[2]), boot=lambda p: (p[0], -p[2]))
    belt = max(p[1] for z, c in m.art if z == "right" for p, _, _ in c)
    lid = lambda c: all(p[2] < -1.1 and .68 < p[1] < belt + .06 for p, _, _ in c) and max(p[0] for p, _, _ in c) - min(p[0] for p, _, _ in c) > .8
    front = max((p[2] for z, c in m.art if z == "bonnet" for p, _, _ in c), default=9)
    lip = lambda c: all(p[2] > front - .03 and p[1] > .66 for p, _, _ in c)  # what is left between the bonnet and the lamps
    m.art = [("bonnet" if z == "boot" and lip(c) else z, c) for z, c in m.art]
    m.art = [(z, c) for z, c in m.art if z != "boot" or (lid(c) and m.name != "CAR_MINIMO")]  # no spoiler, no bumper, no load bed
    box = {}
    for z, c in m.art:
        for p, _, _ in c:
            a, b = flat[z](p)
            q = box.setdefault(z, [a, b, a, b])
            q[:] = [min(q[0], a), min(q[1], b), max(q[2], a), max(q[3], b)]
    r, f = AXLES[m.name]
    for z, c in m.art:
        x, y, w, h = AREA[z]
        a0, b0, a1, b1 = box[z]
        mid = (a0 + a1) / 2
        if z in ("right", "left"):  # the wheels of every car at the same places of the picture
            k = (WHEELS[1] - WHEELS[0]) / (f - r)
            kv = k
            mid = (r + f) / 2 * (1 if z == "right" else -1)
            if m.name == "CAR_MINIMO":
                b0 = -.96  # her face belongs on the drop side of the bed, lower than the cab
        else:                       # as large as the picture allows without leaving a bare border
            k, kv = (w - 2) / (a1 - a0), (h - 2) / (b1 - b0)
            if z != "boot":  # the boot is always seen at a low angle: stretching it does no harm
                k = kv = min(k, kv)
        ids = []
        for p, n, cap in c:
            a, b = flat[z](p)
            u = x + w / 2 + (a - mid) * k
            v = y + 2 + (b - b0) * kv if z in ("right", "left") else y + h / 2 + (b - (b0 + b1) / 2) * kv
            u, v = min(x + w - 1, max(x + 1, u)), min(y + h - 1, max(y + 1, v))
            q = tuple(p[i] + n[i] * LIFT for i in range(3))
            ids.append(art.vert(q, n, cap, (255, 255, 255, 255), (round(u * 2048 / SIZE), round(v * 2048 / SIZE))))
        for i in range(1, len(ids) - 1):
            art.i += [ids[0], ids[i], ids[i + 1]]
