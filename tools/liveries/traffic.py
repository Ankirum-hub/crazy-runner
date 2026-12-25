"""Small pictures for the rare itasha cars of the traffic: python traffic.py -> tools/liveries/traffic/*.png, three times the
size they get in the atlas. tools/paint_itasha.py puts them there. No words: one side of the car shows them mirrored."""
import os, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import girls, render
from livery import slab, chequer, TILT
GIRLS = ("kurumi", "momoka")


def bust(key, k, x, y):
    return f'<g transform="translate({x} {y}) scale({k})">{girls.bust(key, TILT[key])}</g>'


def side(key):
    """192x48, rear of the car on the left; the wheels hide a circle of 17 round (38, 41) and (156, 41)"""
    a, b, c = girls.GIRLS[key]["col"]
    if c == "#ffffff":
        c = "#ffd84e"
    s = '<rect width="192" height="48" fill="#f4f4fb"/>'
    s += slab(-10, 46, 48, 14, a) + slab(40, 5, 48, 14, c) + slab(49, 82, 48, 14, b) + slab(135, 5, 48, 14, c) + slab(144, 4, 48, 14, a)
    s += chequer(6, 2, 6, 3, 5, c, 1.5) + bust(key, .25, 96, 21)
    s += '<path d="M56,0 L55,43 M134,0 L133,43" stroke="#221d33" stroke-width="1" opacity=".55"/><rect y="45.6" width="192" height="2.4" fill="#78749a"/>'
    return s


def bonnet(key):
    """64x64, front of the car at the top, so upside down: she is seen upright from ahead"""
    a, b, c = girls.GIRLS[key]["col"]
    if c == "#ffffff":
        c = "#ffd84e"
    s = f'<rect width="64" height="64" fill="#f4f4fb"/><circle cx="32" cy="32" r="29" fill="{b}"/><circle cx="32" cy="32" r="26.5" fill="none" stroke="{c}" stroke-width="2"/>'
    return f'<g transform="rotate(180 32 32)">{s}{bust(key, .26, 32, 32)}</g>'


def rear(key):
    """64x32 for the rear window, seen from behind"""
    a, b, c = girls.GIRLS[key]["col"]
    return f'<rect width="64" height="32" fill="{b}"/>' + slab(-4, 18, 32, 8, a) + slab(50, 18, 32, 8, a) + bust(key, .19, 32, 15)


if __name__ == "__main__":
    os.makedirs(os.path.join(HERE, "traffic"), exist_ok=True)
    for i, key in enumerate(GIRLS, 1):
        for n, w, h, fn in (("side", 192, 48, side), ("bonnet", 64, 64, bonnet), ("rear", 64, 32, rear)):
            svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{w * 3}" height="{h * 3}" viewBox="0 0 {w} {h}">{fn(key)}</svg>'
            render.png(svg, w * 3, h * 3, os.path.join(HERE, "traffic", f"{n}_{i}.png"))
