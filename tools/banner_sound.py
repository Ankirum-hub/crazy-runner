"""The sound of the game's icon on the HOME menu of the 3DS, 3 seconds at most: src/platform/n3ds/cia/banner.wav.
Usage: python tools/banner_sound.py [start | voice | jingle] [out.wav]   (numpy, ffmpeg and a C compiler, CC)
  start   the engine starts, then Hinata says "Crazy Runner!" (the one in the game)
  voice   Hinata alone
  jingle  a few notes over the engine
Always two channels and 3 seconds at most (https://www.3dbrew.org/wiki/CBMD): the silent sound of the first versions was in
mono, which is probably why a real console chirped like a bird on the icon.
The engine is computed by src/core/engine.c; the voice is the start of assets/romfs/voice/title_1.ogg (VOICEVOX:小夜/SAYO)."""
import os, subprocess, sys, tempfile, wave
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RATE, OUT_RATE, LENGTH = 32000, 22050, 2.95
N = int(RATE * LENGTH)
kind = sys.argv[1] if len(sys.argv) > 1 else "start"
dest = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "src", "platform", "n3ds", "cia", "banner.wav")
rng = np.random.default_rng(31)

def unit(a): return a / np.abs(a).max()
def ramp(a, start, end): # fades, in seconds
    i, o = int(start * RATE), int(end * RATE)
    a = a.copy(); a[:i] *= np.linspace(0, 1, i); a[-o:] *= np.linspace(1, 0, o)
    return a
def put(mix, a, at, vol=1.0):
    i = int(at * RATE); a = a[:len(mix) - i]; mix[i:i + len(a)] += a * vol
def tone(a, lo, hi): # keeps the band between lo and hi, softly
    f = np.fft.rfftfreq(len(a), 1 / RATE)
    return np.fft.irfft(np.fft.rfft(a) / np.sqrt((1 + (lo / np.maximum(f, 1)) ** 4) * (1 + (f / hi) ** 4)), len(a))

def voice():
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", os.path.join(ROOT, "assets", "romfs", "voice", "title_1.ogg"), "-ac", "1", "-ar", str(RATE),
                          "-t", "1.2", "-f", "s16le", "-"], check=True, capture_output=True).stdout
    return ramp(unit(np.frombuffer(raw, np.int16).astype(float)), 0.005, 0.08) # the pause after "Crazy Runner!" starts at 1.04 s
def engine():
    with tempfile.TemporaryDirectory() as d:
        exe = os.path.join(d, "engine.exe")
        subprocess.run([os.environ.get("CC", "cc"), "-std=gnu11", "-O2", os.path.join(ROOT, "tools", "banner_engine.c"), "-o", exe, "-lm"], check=True)
        raw = subprocess.run([exe], check=True, capture_output=True).stdout
    return unit(tone(np.frombuffer(raw, np.int16).astype(float)[:N], 110, 9000)) # the small speakers give nothing lower
def starter(): # three and a half turns of the electric motor
    t = np.arange(int(0.46 * RATE)) / RATE
    turn = 0.55 + 0.45 * np.sin(2 * np.pi * 8.5 * t - 1.2)
    ph = 2 * np.pi * np.cumsum(330 - 70 * turn) / RATE
    a = (np.sin(ph) + 0.6 * np.sin(2 * ph) + 0.45 * np.sin(5 * ph)) * (0.35 + 0.65 * turn) + tone(rng.normal(size=len(t)), 700, 3500) * 1.2 * turn
    return ramp(unit(a), 0.012, 0.05)
def blow_off():
    n = int(0.32 * RATE); t = np.arange(n) / RATE
    return unit(tone(rng.normal(size=n), 1800, 6000) * np.exp(-t * 11) * np.minimum(1, t / 0.01))
def note(midi, length, bright=1.0):
    t = np.arange(int(length * RATE)) / RATE; f = 440 * 2 ** ((midi - 69) / 12)
    a = sum(np.sin(2 * np.pi * f * d * k * t) / k * np.exp(-t * k * 1.6 / bright) for d in (0.997, 1.003) for k in range(1, 9) if f * k < 10000)
    return ramp(a * np.exp(-t * 1.6), 0.004, min(0.12, length / 3))

mix = np.zeros(N)
if kind in ("start", "jingle"):
    low = 0.5 if kind == "jingle" else 1.0
    e = engine()
    if kind == "start": e[int(1.4 * RATE):] *= 0.5 # under the voice
    put(mix, starter(), 0, 0.42 * low); put(mix, e, 0, 0.8 * low); put(mix, blow_off(), 1.34, 0.28 * low)
if kind == "start": put(mix, voice(), 1.52, 1.0)
if kind == "voice": put(mix, voice(), 0.06, 1.0)
if kind == "jingle": # written for the game: A minor, F, G, then A major
    for at, chord in ((0.50, (57, 64, 69, 72)), (0.86, (53, 65, 69, 72)), (1.22, (55, 67, 71, 74)), (1.58, (45, 57, 64, 69, 73, 76))):
        for m in chord: put(mix, note(m, 1.35 if at > 1.5 else 0.34), at, 0.085)
    for at, m, d in ((0.50, 76, .18), (0.68, 79, .18), (0.86, 81, .34), (1.22, 83, .18), (1.40, 86, .18), (1.58, 88, 1.3)): put(mix, note(m, d, 2), at, 0.17)
if kind == "voice": mix = mix[:int(1.35 * RATE)]
mix = np.tanh(unit(ramp(mix, 0.003, 0.08 if kind == "voice" else 0.45)) * 1.25)
mix = np.append(unit(mix) * 0.84, np.zeros(200))
new = np.arange(int(len(mix) * OUT_RATE / RATE)) * RATE / OUT_RATE
pcm = (np.interp(new, np.arange(len(mix)), tone(mix, 1, 9500)) * 32767).clip(-32767, 32767).astype("<i2")
with wave.open(dest, "wb") as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(OUT_RATE); w.writeframes(np.repeat(pcm, 2).tobytes())
print("%s: %s, %.2f s, %d bytes" % (dest, kind, len(pcm) / OUT_RATE, os.path.getsize(dest)))
