"""Converts the songs and host lines to assets/romfs/radio and writes the game's station list and CREDITS.md.
Run by "build.ps1 radio", or "build.ps1 voice" for the lines of Hinata only, inside Blender, which brings the audio reader and encoder (aud).
Without Blender, "python build_radio.py [voice]" does the same with ffmpeg.
A song whose source file is not in music/ keeps the converted file already in the repository."""
import os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
try: import aud
except ImportError: aud = None # ffmpeg instead

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "assets", "romfs", "radio")
RATE, MAX_SECONDS, FADE, LOUDNESS = 32000, 110, 3.0, 0.15
LINKS = {"CC0 1.0": "https://creativecommons.org/publicdomain/zero/1.0/", "CC BY 4.0": "https://creativecommons.org/licenses/by/4.0/",
         "CC BY 3.0": "https://creativecommons.org/licenses/by/3.0/", "PUBLIC DOMAIN": "https://creativecommons.org/publicdomain/mark/1.0/"}

def convert(src, dst, channels, bitrate, level, even=0.0, seconds=MAX_SECONDS):
    if aud: a = aud.Sound(src).resample(RATE, aud.RESAMPLE_QUALITY_HIGH if hasattr(aud, "RESAMPLE_QUALITY_HIGH") else 2).data()
    else: a = np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", src, "-ar", str(RATE), "-ac", str(channels), "-f", "f32le", "-"], check=True, capture_output=True).stdout, np.float32).reshape(-1, channels)
    a = np.asarray(a, dtype=np.float32).reshape(len(a), -1)
    a = a[:, :1] if channels == 1 else np.repeat(a, 2, 1) if a.shape[1] == 1 else a[:, :2]
    loud = np.flatnonzero(np.abs(a).max(1) > 0.004)
    a = a[loud[0]:loud[-1] + 1][:int(seconds) * RATE]
    if even: # brings the quiet passages closer to the loud ones, over 4 seconds, so that the engine does not cover them
        w = 4 * RATE
        c = np.concatenate(([0.0], np.cumsum((a.astype(np.float64) ** 2).mean(1))))
        i = np.arange(len(a))
        lo, hi = np.maximum(i - w // 2, 0), np.minimum(i + w // 2, len(a))
        env = np.sqrt((c[hi] - c[lo]) / (hi - lo)) + 0.003
        a = a * (env ** -even).astype(np.float32)[:, None]
    a = a * (level / np.sqrt((a ** 2).mean()))
    over = np.abs(a) > 0.7 # soft limit
    a[over] = np.sign(a[over]) * (0.7 + 0.28 * np.tanh((np.abs(a[over]) - 0.7) / 0.28))
    n = min(int((FADE if channels == 2 else 0.05) * RATE), len(a))
    a[-n:] *= np.linspace(1, 0, n, dtype=np.float32)[:, None]
    if aud: aud.Sound.buffer(np.ascontiguousarray(a, dtype=np.float32), RATE).write(dst, RATE, channels, aud.FORMAT_S16, aud.CONTAINER_OGG, aud.CODEC_VORBIS, bitrate * 1000)
    else: subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(RATE), "-ac", str(channels), "-i", "-", "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact", "-c:a", "libvorbis", "-b:a", "%dk" % bitrate, dst], check=True, input=np.ascontiguousarray(a, dtype=np.float32).tobytes())
    return len(a) / RATE

def rows(name):
    for line in open(os.path.join(ROOT, "tools", "radio", name), encoding="utf-8"):
        line = line.strip()
        if line and not line.startswith("#"):
            yield line

os.makedirs(OUT, exist_ok=True)
hosts = [r.split("|") for r in rows("hosts.txt")]
listing, credit, jobs = [], [], []
credit.append("""# Music and voice credits

Made by tools/radio/build_radio.py from tools/radio/stations.txt. Do not edit by hand.
Songs are converted to 32 kHz Ogg Vorbis, levelled, and shortened with a fade-out when longer than %d seconds.
FreeVibeVault makes its music with AI assistance (https://freevibevault.com/about) and asks for this credit:
Music by FreeVibeVault via FreeVibeVault (https://freevibevault.com).
The Superrichmimi songs are marked on their pages as generated, wholly or partly, by AI.
""" % MAX_SECONDS)
for row in rows("stations.txt"):
    if row.startswith("["):
        name, freq, style, host, prefix, voice, kbps, even = [x.strip() for x in row.strip("[] ").split("|")]
        listing.append("station|%s|%s|%s" % (name, freq, style))
        credit.append("\n## %s %s\n\nHost %s: %s (https://voicevox.hiroshiba.jp)\n" % (name, freq, host, voice))
        for h in hosts:
            if h[0].startswith(prefix + "_"):
                feat = re.fullmatch(prefix + r"_([a-z]+)_\d", h[0]) # said over the music, after a fine piece of driving
                listing.append("react|%s.ogg|%s" % (h[0], feat[1]) if feat else "host|%s.ogg|%s|%s" % (h[0], h[6], host))
                jobs.append((os.path.join(ROOT, "build", "voices", h[0] + ".wav"), h[0] + ".ogg", 1, 56, 0.17))
    else:
        f, title, artist, lic, url, *longer = [x.strip() for x in row.split("|")]
        base = os.path.splitext(f)[0] + ".ogg"
        listing.append("track|%s|%s|%s" % (base, title, artist))
        by = " ([%s](%s))" % (lic, LINKS[lic]) if lic in LINKS else " (%s)" % lic
        credit.append("- \"%s\" by %s%s, %s" % (title, artist, by, url))
        jobs.append((os.path.join(ROOT, "music", f), base, 2, int(kbps), LOUDNESS, float(even), *longer))
VOICE, voice = os.path.join(ROOT, "assets", "romfs", "voice"), []
if sys.argv[-1] == "voice": jobs = [] # the radio stays as it is
os.makedirs(VOICE, exist_ok=True)
for line in open(os.path.join(ROOT, "tools", "voice", "lines.txt"), encoding="utf-8"):
    f = line.strip().split("|")
    if line[0] == "#" or len(f) != 4: continue # comments and moods
    if len(f[0]) > 27 or len(f[3]) > 42 or f[3] != f[3].upper(): raise SystemExit("line too long, or caption not in capitals: " + f[0])
    voice.append(f[0] + "|" + f[3])
    if sys.argv[-1] == "voice": jobs.append((os.path.join(ROOT, "build", "voices", "hinata_" + f[0] + ".wav"), "../voice/" + f[0] + ".ogg", 1, 48, 0.17))
credit.append("\n## HINATA, THE DRIVER\n\nVoice: VOICEVOX:小夜/SAYO (https://voicevox.hiroshiba.jp, https://316soramegu.wixsite.com/sayo-official/guideline)\n")
credit.append("\n## LETTERS ON SCREEN\n\nInter, Copyright The Inter Project Authors (https://github.com/rsms/inter), SIL Open Font License 1.1\n")
for old in os.listdir(VOICE):
    if old.endswith(".ogg") and not any(v.startswith(old[:-4] + "|") for v in voice): os.remove(os.path.join(VOICE, old))
open(os.path.join(VOICE, "voice.txt"), "w", encoding="ascii", newline="\n").write("\n".join(voice) + "\n")
ONLY = os.environ.get("ONLY", "").split() # to convert a few songs only: names, separated by spaces
def run(j):
    dst = os.path.join(OUT, j[1])
    if sys.argv[-1] == "voice" and os.path.exists(j[0]) and os.path.exists(dst) and os.path.getmtime(dst) > os.path.getmtime(j[0]): return j[1] + " unchanged"
    if os.path.exists(dst) and ONLY and not any(o in j[1] for o in ONLY): return j[1] + " kept"
    if os.path.exists(j[0]): return "%s %.0f s %d KB" % (j[1], convert(j[0], dst, *j[2:]), os.path.getsize(dst) // 1024)
    if os.path.exists(dst): return j[1] + " kept"
    raise SystemExit("missing source: " + j[0])
with ThreadPoolExecutor(6) as pool:
    for r in pool.map(run, jobs): print(r)
open(os.path.join(OUT, "stations.txt"), "w", encoding="ascii", newline="\n").write("\n".join(listing) + "\n")
open(os.path.join(ROOT, "CREDITS.md"), "w", encoding="utf-8", newline="\n").write("\n".join(credit) + "\n")
