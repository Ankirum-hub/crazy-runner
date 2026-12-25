"""Contact sheet of the characters: python sheet.py out.png"""
import sys, os
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import girls, render
TILT = dict(kurumi=-4, hinata=5, shiori=0, lune=4, momoka=-5)
s = ""
for n, (k, g) in enumerate(girls.GIRLS.items()):
    x = 20 + n * 380
    c = g["col"]
    s += f'<svg x="{x}" y="20" width="360" height="520" viewBox="-180 -230 360 520"><rect x="-180" y="-230" width="360" height="520" rx="18" fill="{c[1]}"/><path d="M-180,160 L180,-160 V60 L-180,290 Z" fill="{c[0]}" opacity=".85"/>'
    s += girls.bust(k, TILT[k]) + f'<rect x="-180" y="222" width="360" height="68" fill="#14101f"/><text x="0" y="256" text-anchor="middle" font-family="Arial Black" font-size="32" font-style="italic" fill="#fff">{g["name"]}</text><text x="0" y="279" text-anchor="middle" font-family="Arial Black" font-size="15" letter-spacing="3" fill="{c[2]}">{g["tag"]}</text></svg>'
render.png(f'<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="560"><rect width="1920" height="560" fill="#201a30"/>{s}</svg>', 1920, 560, sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 1)
