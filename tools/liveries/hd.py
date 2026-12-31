"""The liveries four times finer, for Windows, and the itasha pictures of the traffic at the size tools/paint.py wants with
CR_HD=3: python hd.py <folder for livery_*.png> <folder for the traffic>"""
import os, sys
from concurrent.futures import ThreadPoolExecutor
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import girls, livery, race, render, traffic

out, cars = sys.argv[1:3]
os.makedirs(out, exist_ok=True); os.makedirs(cars, exist_ok=True)
K = 6  # SS in tools/paint.py when CR_HD = 3
jobs = [((race.art(k) if k in race.TEAMS else livery.art(k)), livery.SIZE, livery.SIZE, os.path.join(out, f"livery_{k}.png"), 4) for k in (*girls.GIRLS, *race.TEAMS)]
for i, key in enumerate(traffic.GIRLS, 1):
    for n, w, h, fn in (("side", 192, 48, traffic.side), ("bonnet", 64, 64, traffic.bonnet), ("rear", 64, 32, traffic.rear)):
        W, H = w * K, h * K
        svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {w} {h}">{fn(key)}</svg>'
        jobs.append((svg, W, H, os.path.join(cars, f"{n}_{i}.png"), 1))
with ThreadPoolExecutor(6) as pool:
    list(pool.map(lambda j: render.png(*j), jobs))
