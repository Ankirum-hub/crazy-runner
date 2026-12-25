"""Speaks tools/radio/hosts.txt, or tools/voice/lines.txt (Hinata), with VOICEVOX CORE into build/voices/*.wav.
Usage: python voices.py [voice]  (any 64-bit Python 3; VOICEVOX = folder with the core, the dictionary and the .vvm files)"""
import ctypes as C, glob, json, os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VV = os.environ.get("VOICEVOX") or os.path.expanduser(r"~\CrazyRunnerTools\voicevox")
def one(p):
    return glob.glob(os.path.join(VV, p))[0]
class Load(C.Structure): _fields_ = [("filename", C.c_char_p)]
class Init(C.Structure): _fields_ = [("mode", C.c_int32), ("threads", C.c_uint16)]
class Flag(C.Structure): _fields_ = [("upspeak", C.c_bool)]
vv = C.CDLL(one(r"voicevox_core-*\lib\voicevox_core.dll"))
vv.voicevox_error_result_to_message.restype = C.c_char_p
def ck(rc):
    if rc: sys.exit("VOICEVOX: " + vv.voicevox_error_result_to_message(rc).decode())
P = C.c_void_p
ort, ojt, syn = P(), P(), P()
vv.voicevox_make_default_initialize_options.restype = Init
vv.voicevox_make_default_synthesis_options.restype = Flag
ck(vv.voicevox_onnxruntime_load_once(Load(one(r"voicevox_onnxruntime-*\lib\voicevox_onnxruntime.dll").encode()), C.byref(ort)))
ck(vv.voicevox_open_jtalk_rc_new(one("open_jtalk_dic*").encode(), C.byref(ojt)))
ck(vv.voicevox_synthesizer_new(ort, ojt, vv.voicevox_make_default_initialize_options(), C.byref(syn)))
class OnExisting(C.Structure): _fields_ = [("mode", C.c_int32)]
vv.voicevox_make_default_load_voice_model_options.restype = OnExisting
for f in glob.glob(os.path.join(VV, "*.vvm")):
    m = P()
    ck(vv.voicevox_voice_model_file_open(f.encode(), C.byref(m)))
    ck(vv.voicevox_synthesizer_load_voice_model(syn, m, vv.voicevox_make_default_load_voice_model_options()))
out = os.path.join(ROOT, "build", "voices")
os.makedirs(out, exist_ok=True)
def lines():
    hinata, mood = "voice" in sys.argv[1:], {}
    for line in open(os.path.join(ROOT, "tools", "voice" if hinata else "radio", "lines.txt" if hinata else "hosts.txt"), encoding="utf-8"):
        f = line.strip().split("|")
        if line.startswith("#") or not line.strip(): continue
        if not hinata: yield f[:6]
        elif f[0][0] == "@": mood[f[0][1:]] = f[1:]
        else: yield ["hinata_" + f[0]] + mood[f[1]] + [f[2]]
for name, style, speed, pitch, inton, text in lines():
    note, said = os.path.join(out, name + ".txt"), "|".join((style, speed, pitch, inton, text)) # only what has changed is spoken again
    if os.path.exists(note) and open(note, encoding="utf-8").read() == said and os.path.exists(note[:-3] + "wav"): continue
    q, n, wav = C.c_char_p(), C.c_size_t(), C.POINTER(C.c_uint8)()
    ck(vv.voicevox_synthesizer_create_audio_query(syn, text.encode(), C.c_uint32(int(style)), C.byref(q)))
    d = json.loads(q.value)
    for keys, v in ((("speedScale", "speed_scale"), speed), (("pitchScale", "pitch_scale"), pitch), (("intonationScale", "intonation_scale"), inton)):
        d[keys[0] if keys[0] in d else keys[1]] = float(v)
    ck(vv.voicevox_synthesizer_synthesis(syn, json.dumps(d).encode(), C.c_uint32(int(style)),
       vv.voicevox_make_default_synthesis_options(), C.byref(n), C.byref(wav)))
    open(os.path.join(out, name + ".wav"), "wb").write(C.string_at(wav, n.value))
    open(note, "w", encoding="utf-8").write(said)
    kana = d.get("kana")
    print(name, round((n.value - 44) / 48000, 1), "s", kana)
