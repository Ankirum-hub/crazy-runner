"""SVG to PNG with a headless Chrome or Edge, both of which draw text and shapes the same way."""
import os, subprocess, tempfile, shutil
CANDIDATES = [os.environ.get("BROWSER_EXE", ""), r"C:\Program Files\Google\Chrome\Application\chrome.exe", r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"]


def png(svg, w, h, out, scale=1):
    exe = next(c for c in CANDIDATES if c and os.path.exists(c))
    tmp = tempfile.mkdtemp()
    page, shot = os.path.join(tmp, "a.html"), os.path.join(tmp, "a.png")
    open(page, "w", encoding="utf-8").write(f'<meta charset="utf-8"><style>*{{margin:0}}body{{overflow:hidden;background:transparent}}svg{{display:block}}</style>{svg}')
    subprocess.run([exe, "--headless=new", "--disable-gpu", "--no-first-run", f"--user-data-dir={tmp}/p", "--hide-scrollbars", "--default-background-color=00000000",
                    f"--force-device-scale-factor={scale}", f"--window-size={w},{h}", f"--screenshot={shot}", "file:///" + page.replace("\\", "/")], check=True, capture_output=True, timeout=90)
    shutil.copy(shot, out)
    shutil.rmtree(tmp, ignore_errors=True)
