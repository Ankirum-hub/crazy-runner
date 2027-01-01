"""Paints the letters, icons and round corners of the 2D screens: src/gen/ui.png (white, only the alpha counts) and
src/gen/ui_uv.h. Run by "build.ps1 ui" with any Python 3; needs Chrome or Edge, and the Inter font that comes with Blender.
With "hd": the same layout four times finer for Windows (src/hd/ui.png), plus a few signs that only Windows needs (src/gen/ui_pc_uv.h).
Every size is drawn 8 times larger, set on whole pixels, then averaged: the 3DS shows one texel per pixel."""
import base64, json, os, re, struct, subprocess, sys, tempfile, shutil, zlib
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "liveries"))
from render import CANDIDATES
from stamp_icons import STAMPS
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZE = 512
WIDE = 1024  # two squares side by side: the right half of the space holds the stamps
K = 4 if "hd" in sys.argv else 1  # texels per pixel of the console
ALL = "".join(map(chr, range(33, 91))) + "~"
DIGITS = "0123456789"
# name: height of a capital in pixels, slanted, characters, weight, width, space between letters
SETS = [("1", 8, 0, ALL, 640, .84, .9), ("2", 14, 0, ALL, 700, .80, 1.2), ("2S", 14, 1, ALL, 800, .80, 1.2), ("3", 21, 0, ALL, 750, .78, 1.6), ("3S", 21, 1, ALL, 850, .78, 1.6),
        ("4S", 28, 1, DIGITS, 850, .80, 2), ("5S", 35, 1, "ABCDEGHOPRSTU!", 900, .82, 2), ("7S", 49, 1, DIGITS, 900, .80, 3), ("KEY", 11, 0, ALL, 750, .88, 1)]
ICONS = [("WRENCH", (14, 28, 80)), ("COIN", (14,)), ("STICK", (26,)), ("UP", (14,)), ("DOWN", (14,)), ("FLAG", (12,)), ("CUP", (12,)), ("EXIT", (12, 24)), ("DEGUCHI", (36,)), ("MAGNET", (12,)), ("BOLT", (12,)), ("NOTE", (12,)),
         ("PARKING", (24, 12)), ("COFFEE", (12, 24)), ("RAMEN", (12, 24)), ("FUEL", (12, 24)), ("CAT", (12, 24)), ("CATBODY", (40,)), ("CATINK", (40,)), ("CATPAW", (40,))]
RADII = (2, 3, 4, 6, 7, 8, 9, 10, 12, 13, 14)
EXTRA = [(n, z) for n in ("CROSS", "CIRCLE", "SQUARE", "TRIANGLE") for z in (12, 16)]  # buttons of a PlayStation pad
PAGE = r"""<meta charset="utf-8"><style>@font-face{font-family:UI;src:url(data:font/woff2;base64,%FONT%);font-weight:100 900}</style><pre id="o"></pre><script>
const K=%K%,N=%SIZE%*K,M=%WIDE%*K,S=8,Q=S/K,EXTRA=%EXTRA%,SETS=%SETS%,ICONS=%ICONS%,RADII=%RADII%,A=new Uint8Array(M*N),out={glyph:{},fine:{},icon:{},corner:{}};
let px=3,py=0,row=2;for(let y=0;y<2*K;y++)for(let x=0;x<2*K;x++)A[y*M+x]=255; // the plain spot
function cell(w,h,draw,power){ // draws in units of one final pixel
  if(px+w+1>M/K){px=0;py+=row+1;row=0}
  const c=document.createElement('canvas');c.width=w*S;c.height=h*S;const g=c.getContext('2d');g.scale(S,S);g.fillStyle=g.strokeStyle='#fff';draw(g);
  const d=g.getImageData(0,0,w*S,h*S).data;
  if(py+h>N/K)throw 'full';
  for(let y=0;y<h*K;y++)for(let x=0;x<w*K;x++){let t=0;for(let j=0;j<Q;j++)for(let i=0;i<Q;i++)t+=d[((y*Q+j)*w*S+x*Q+i)*4+3];A[(py*K+y)*M+px*K+x]=Math.round(255*Math.pow(t/(Q*Q*255),K>1?1:power))}
  const at=[px,py,w,h];px+=w+1;row=Math.max(row,h);return at}
const TAU=Math.PI*2;
function poly(g,p){g.beginPath();for(let i=0;i<p.length;i+=2)g.lineTo(p[i],p[i+1]);g.closePath();g.fill()}
function ring(g,x,y,r,w){g.lineWidth=w;g.beginPath();g.arc(x,y,r,0,TAU);g.stroke()}
const DRAW={ // in a square of 24
 WRENCH(g){g.lineCap='round';g.lineWidth=5.4;g.beginPath();g.moveTo(5.2,18.8);g.lineTo(15,9);g.stroke();g.beginPath();g.arc(16.4,7.6,6.6,0,TAU);g.fill();
   g.globalCompositeOperation='destination-out';g.lineWidth=5;g.lineCap='butt';g.beginPath();g.moveTo(16.2,7.8);g.lineTo(25,-1);g.stroke();g.beginPath();g.arc(16.2,7.8,2.5,0,TAU);g.fill();g.beginPath();g.arc(5.4,18.6,1.5,0,TAU);g.fill()},
 COIN(g){g.beginPath();g.ellipse(12,12,9.5,11.5,0,0,TAU);g.fill();g.globalCompositeOperation='destination-out';g.fillRect(10,6.5,4,11)},
 STICK(g){g.beginPath();g.arc(12,12,4.2,0,TAU);g.fill();poly(g,[0.8,12,6.2,6.6,6.2,17.4]);poly(g,[23.2,12,17.8,6.6,17.8,17.4])},
 UP(g){poly(g,[12,1.5,22,12,15.5,12,15.5,22,8.5,22,8.5,12,2,12])},
 DOWN(g){poly(g,[12,17,22,7.5,15.5,7.5,15.5,1,8.5,1,8.5,7.5,2,7.5]);g.fillRect(2,19.5,20,3)},
 FLAG(g){g.fillRect(3,1,3,22);poly(g,[6,2,22,2,17.5,8,22,14,6,14])},
 CUP(g){g.beginPath();g.moveTo(6,1.5);g.lineTo(18,1.5);g.lineTo(18,8);g.arc(12,8,6,0,Math.PI);g.closePath();g.fill();g.lineWidth=2.2;g.beginPath();g.arc(6,6,3.6,.5,TAU-1.2,false);g.stroke();g.beginPath();g.arc(18,6,3.6,-2,2.6,false);g.stroke();g.fillRect(10.4,13,3.2,6);g.fillRect(6,19,12,3.5)},
 EXIT(g){g.fillRect(16.5,1,4.6,22);g.lineWidth=4.6;g.beginPath();g.moveTo(18.8,20);g.lineTo(8,9.2);g.stroke();poly(g,[2,3.2,14,3.2,2,15.2])}, // the lane that leaves to the left
 DEGUCHI(g){const r=(x,y,w,h)=>g.fillRect(x/3*2,2.3+y/3*2,w/3*2,h/3*2); // "exit" in Japanese, in 36ths: two letters of 17
   r(7,0,3,17);r(2,2,2.6,6);r(12.4,2,2.6,6);r(2,6,13,2.6);r(0.6,10,2.6,7);r(13.8,10,2.6,7);r(0.6,14.6,15.8,2.6);
   r(20,2,2.8,15);r(32,2,2.8,15);r(20,2,14.8,2.6);r(20,12.6,14.8,2.6)},
 MAGNET(g){g.lineWidth=6;g.beginPath();g.moveTo(5,23);g.lineTo(5,11);g.arc(12,11,7,Math.PI,0);g.lineTo(19,23);g.stroke();g.globalCompositeOperation='destination-out';g.fillRect(0,16,24,2.2)},
 BOLT(g){poly(g,[14.5,0.5,3.5,13.5,11,13.5,8.5,23.5,20.5,9.5,13,9.5])},
 NOTE(g){g.beginPath();g.ellipse(7,19,5,4,-.3,0,TAU);g.fill();g.fillRect(9.4,2,2.6,17);poly(g,[9.4,1,20,4.5,20,10,9.4,6.5])},
 PARKING(g){g.lineWidth=2.4;g.strokeRect(1.2,1.2,21.6,21.6);g.lineWidth=3.6;g.beginPath();g.moveTo(8.6,20);g.lineTo(8.6,6.2);g.lineTo(12.4,6.2);g.arc(12.4,9.8,3.6,-Math.PI/2,Math.PI/2);g.lineTo(8.6,13.4);g.stroke()},
 COFFEE(g){poly(g,[4,9,18,9,16.4,23,5.6,23]);g.fillRect(3,6.2,16,3);g.lineWidth=2;g.beginPath();g.arc(18.4,14,3.4,-1.5,1.7);g.stroke();for(const x of [7.5,12.5]){g.beginPath();g.moveTo(x,5);g.quadraticCurveTo(x-1.8,3.4,x,2.4);g.quadraticCurveTo(x+1.6,1.4,x,0);g.stroke()}},
 RAMEN(g){g.beginPath();g.moveTo(1,11.5);g.lineTo(23,11.5);g.arc(12,11.5,11,0,Math.PI);g.closePath();g.fill();g.fillRect(7,20.5,10,3);g.lineWidth=2;g.lineCap='round';g.beginPath();g.moveTo(9,9.6);g.lineTo(21.5,1.4);g.moveTo(13.5,9.6);g.lineTo(23,4.6);g.stroke();g.beginPath();g.arc(6,9.8,2.8,Math.PI,0);g.fill()},
 FUEL(g){g.fillRect(3,2,11.5,21);g.fillRect(1.6,20.6,14.4,2.6);g.lineWidth=2.2;g.beginPath();g.moveTo(14.5,12);g.lineTo(17.6,12);g.lineTo(17.6,18.6);g.arc(19.6,18.6,2,Math.PI,0,true);g.lineTo(21.6,8);g.lineTo(17.6,4);g.stroke();g.globalCompositeOperation='destination-out';g.fillRect(5.4,4.6,6.7,5.6)},
 CAT(g){poly(g,[4.6,1.6,10,5,4.4,9]);poly(g,[17.4,1.6,12,5,17.6,9]);g.beginPath();g.ellipse(11,9,7,5.4,0,0,TAU);g.fill();g.beginPath();g.ellipse(11,18,7,5.8,0,0,TAU);g.fill();g.lineWidth=4;g.lineCap='round';g.beginPath();g.moveTo(16.4,16);g.lineTo(20.8,12.4);g.lineTo(20.8,6);g.stroke();
   g.globalCompositeOperation='destination-out';g.lineWidth=1.5;for(const x of [8,14]){g.beginPath();g.arc(x,9.6,1.7,Math.PI,0);g.stroke()}g.fillRect(4,13.2,14,1.3)},
 // the lucky cat of the dashboard: three pictures in the same square, each with its own colour; the paw moves
 CATBODY(g){poly(g,[3.4,1,9.6,4,3,9.4]);poly(g,[16.6,1,10.4,4,17,9.4]);g.beginPath();g.ellipse(10,8.4,7.4,5.9,0,0,TAU);g.fill();g.beginPath();g.ellipse(10,17.4,7.2,6.2,0,0,TAU);g.fill()},
 CATINK(g){g.lineCap='round';g.lineWidth=.95;for(const x of [6.9,13.1]){g.beginPath();g.arc(x,8.9,1.45,Math.PI*1.08,-Math.PI*.08);g.stroke()}poly(g,[9.2,9.9,10.8,9.9,10,10.9]);g.lineWidth=.7;g.beginPath();g.arc(9.1,11,.9,0,Math.PI);g.moveTo(11.8,11);g.arc(10.9,11,.9,0,Math.PI);g.stroke();
   for(const s of [-1,1])for(const k of [0,1]){g.beginPath();g.moveTo(10+s*4.9,10.4+k*1.1);g.lineTo(10+s*8.2,10+k*2);g.stroke()}},
 CATPAW(g){g.lineWidth=3.9;g.lineCap='round';g.beginPath();g.moveTo(16,16);g.lineTo(20.6,12.6);g.lineTo(20.6,6);g.stroke();g.beginPath();g.arc(20.4,5.2,2.7,0,TAU);g.fill()},
 CROSS(g){g.lineWidth=3.4;g.lineCap='round';g.beginPath();g.moveTo(5,5);g.lineTo(19,19);g.moveTo(19,5);g.lineTo(5,19);g.stroke()},
 CIRCLE(g){ring(g,12,12,8.2,3.2)},
 SQUARE(g){g.lineWidth=3.2;g.strokeRect(4.6,4.6,14.8,14.8)},
 TRIANGLE(g){g.lineWidth=3;g.lineJoin='round';g.beginPath();g.moveTo(12,3.6);g.lineTo(21,19);g.lineTo(3,19);g.closePath();g.stroke()}};
%STAMPS%
document.fonts.load('700 40px UI').then(()=>{
 if(!document.fonts.check('700 40px UI'))throw 'no font';
 const m=document.createElement('canvas').getContext('2d');
 for(const [name,cap,slant,chars,weight,sx,gap] of SETS){
  const em=cap/0.7273,font=weight+' '+em*S+'px UI',set={},k=slant?0.21:0;m.font=font;
  const fixed=Math.round(m.measureText('0').width/S*sx+gap*.6);
  for(const ch of chars){
   const s=ch=='~'?'\u00c9':ch,t=m.measureText(s),up=Math.ceil(t.actualBoundingBoxAscent/S-0.35),dn=Math.max(0,Math.ceil(t.actualBoundingBoxDescent/S-0.35));
   const l=-t.actualBoundingBoxLeft/S*sx,r=t.actualBoundingBoxRight/S*sx,digit=ch>='0'&&ch<='9';
   const w=Math.ceil(r-l+0.1+k*(up+dn)),adv=digit?fixed:Math.max(2,Math.round(t.width/S*sx+(cap<10?gap*.6:gap*.3)));
   const at=cell(w,up+dn,g=>{g.font=weight+' '+em+'px UI';g.transform(sx,0,-k,1,-l+k*0,up);g.transform(1,0,0,1,0,0);if(k)g.translate(-0,0);g.translate(k?k*dn/sx:0,0);g.fillText(s,0,0)},cap<12?0.8:0.92);
   (out.fine[name]??={})[ch]=[Math.round(4*(digit?(fixed-(r-l))/2:Math.max(0,l))),Math.round(4*(digit?fixed:t.width/S*sx+(cap<10?gap*.6:gap*.3)))]; // in quarters
   set[ch]=[...at,digit?Math.round((adv-(r-l))/2):Math.max(0,Math.round(l)),-up,adv]}
  out.glyph[name]=set}
 for(const [name,sizes] of ICONS)for(const z of sizes)out.icon[name+z]=cell(z,z,g=>{g.scale(z/24,z/24);DRAW[name](g)},0.9);
 for(let i=0;i<STAMP.length;i++)for(const [z,b] of [[36,0],[72,1]])out.icon['STAMP'+z+'_'+i]=cell(z,z,g=>stamp(g,z,i*2+b),1);
 for(const r of RADII)out.corner[r]=cell(r+1,r+1,g=>{g.beginPath();g.arc(r,r,r,0,TAU);g.fill();g.fillRect(r,0,1,r+1);g.fillRect(0,r,r+1,1)},1); // one more row, so that enlarged corners have no seam
 // the signature of the title, tilted: one picture per line, both in the same square, so that each has its own colour
 const sign=(name,words,cap,wide,y)=>{out.icon[name]=cell(72,72,g=>{g.translate(36,36);g.rotate(-10*Math.PI/180);g.font='900 '+cap/0.7273+'px UI';g.textAlign='center';
   g.transform(1,0,-0.21,1,0,y);g.scale(wide/g.measureText(words).width,1);g.fillText(words,0,0)},0.85)};
 sign('SIGN_BY','A GAME BY',9,60,-7);sign('SIGN_ANKI','ANKI',19,62,16);
 for(const [name,z] of EXTRA)out.icon[name+z]=cell(z,z,g=>{g.scale(z/24,z/24);DRAW[name](g)},1);
 let b='';for(const v of A)b+=String.fromCharCode(v);out.rows=py+row;out.alpha=btoa(b);document.getElementById('o').textContent='BEGIN'+JSON.stringify(out)+'END';
}).catch(e=>document.getElementById('o').textContent='ERROR '+e);
</script>"""


def chunk(k, d):
    return struct.pack(">I", len(d)) + k + d + struct.pack(">I", zlib.crc32(k + d))


def main():
    font = os.environ["UI_FONT"]
    page = PAGE.replace("%SIZE%", str(SIZE)).replace("%WIDE%", str(WIDE)).replace("%STAMPS%", STAMPS).replace("%K%", str(K)).replace("%EXTRA%", json.dumps(EXTRA if K > 1 else [])).replace("%SETS%", json.dumps(SETS)).replace("%ICONS%", json.dumps(ICONS)).replace("%RADII%", json.dumps(RADII))
    page = page.replace("%FONT%", base64.b64encode(open(font, "rb").read()).decode())
    exe = next(c for c in CANDIDATES if c and os.path.exists(c))
    tmp = tempfile.mkdtemp()
    f = os.path.join(tmp, "ui.html")
    open(f, "w", encoding="utf-8").write(page)
    dom = subprocess.run([exe, "--headless=new", "--disable-gpu", "--no-first-run", f"--user-data-dir={tmp}/p", "--virtual-time-budget=20000", "--dump-dom", "file:///" + f.replace("\\", "/")],
                         check=True, capture_output=True, timeout=110).stdout.decode("utf-8")
    shutil.rmtree(tmp, ignore_errors=True)
    found = re.search(r"BEGIN(\{.*?\})END</pre>", dom, re.S)
    if not found:
        sys.exit("paint_ui: " + (re.search(r"ERROR[^<]*", dom) or [dom[-300:]])[0])
    d = json.loads(found[1].replace("&lt;", "<").replace("&gt;", ">").replace("&amp;", "&"))
    a = base64.b64decode(d["alpha"])
    n, m = SIZE * K, WIDE * K
    raw = b"".join(b"\0" + b"".join(b"\xff\xff\xff" + a[y * m + x:y * m + x + 1] for x in range(m)) for y in range(n))
    gen = os.path.join(ROOT, "src", "gen")
    hd = os.path.join(ROOT, "src", "hd")
    os.makedirs(hd, exist_ok=True)
    open(os.path.join(hd if K > 1 else gen, "ui.png"), "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", m, n, 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
    own = [n + str(z) for n, z in EXTRA]
    o = ["/* Made by tools/paint_ui.py: places in ui.png, in texels. Do not edit by hand. */", "#ifndef CR_UI_UV_H", "#define CR_UI_UV_H", "#define UI_SIZE %d" % SIZE, "#define UI_WIDE %d" % WIDE,
         "typedef struct { short u, v; unsigned char w, h; signed char x, y; unsigned char adv; } UiGlyph; /* x, y: from the pen on the base line */",
         "enum { " + ", ".join("UF_" + s[0] for s in SETS) + ", UF_COUNT };", "static const UiGlyph UI_GLYPH[UF_COUNT][59] = { /* from '!'; the last one is an E with an acute accent */"]
    for s in SETS:
        o.append("    { /* %s */" % s[0])
        for c, g in d["glyph"][s[0]].items():
            o.append("        [%d] = { %s }," % (58 if c == "~" else ord(c) - 33, ", ".join(map(str, g))))
        o.append("    },")
    o += ["};", "typedef struct { short u, v, size; } UiIcon;"]
    o += ["#define UI_%s ((UiIcon){ %d, %d, %d })" % (k, v[0], v[1], v[2]) for k, v in d["icon"].items() if k not in own and not k.startswith("STAMP")]
    o += ["static const UiIcon UI_STAMP[2][24] = { /* small, large; by PlaceId */"] + ["    { " + ", ".join("{ %d, %d, %d }" % tuple(d["icon"]["STAMP%d_%d" % (z, i)][:3]) for i in range(24)) + " }," for z in (36, 72)] + ["};"]
    o += ["static const UiIcon UI_CORNER[] = { " + ", ".join("[%s] = { %d, %d, %s }" % (r, v[0], v[1], r) for r, v in d["corner"].items()) + " }; /* top left quarter of a disc, by radius */", "#endif", ""]
    if K > 1:
        assert open(os.path.join(gen, "ui_uv.h")).read() == "\n".join(o), "layout differs from src/gen: run build.ps1 ui first"
        open(os.path.join(gen, "ui_pc_uv.h"), "w", newline="\n").write("/* Made by tools/paint_ui.py hd: signs that are only in src/hd/ui.png. */\n" + "".join("#define UI_%s ((UiIcon){ %d, %d, %d })\n" % (k, *d["icon"][k][:3]) for k in own)
            + "/* where a letter stands and how far the next one is, in quarters of a pixel of the console */\nstatic const unsigned char UI_FINE[UF_COUNT][59][2] = {\n"
            + "".join("    { " + ", ".join("[%d] = { %d, %d }" % (58 if c == "~" else ord(c) - 33, *v) for c, v in d["fine"][s[0]].items()) + " },\n" for s in SETS) + "};\n")
    else:
        open(os.path.join(gen, "ui_uv.h"), "w", newline="\n").write("\n".join(o))
    print("ui.png: %d of %d rows used" % (d["rows"], SIZE))


main()
