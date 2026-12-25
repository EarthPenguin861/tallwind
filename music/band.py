"""A small band. Scores are plain Python; a sampled instrument plays each part, and the mix is made so every piece loops without a seam."""
import ctypes as C, os, re, subprocess, sys, numpy as np
SR = 44100; SF = os.environ.get("SOUNDFONT", os.path.join(os.path.dirname(os.path.abspath(__file__)), "../build/work/sf/MuseScore_General.sf2"))
NAMES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
def midi(s): m = re.fullmatch(r"([A-G])([#b]*)(-?\d)", s); return 12 * (int(m[3]) + 1) + NAMES[m[1]] + m[2].count("#") - m[2].count("b")
def tune(s, up=0):   # "A4:.5 r:1 D3+A3:2 | ..." -> [(beat, length, pitch)]
    out, t = [], 0.
    for w in s.replace("|", " ").split():
        p, d = w.split(":"); d = float(d)
        if p != "r": out += [(t, d, midi(q) + up) for q in p.split("+")]
        t += d
    return out
QUAL = {"": (0,4,7), "m": (0,3,7), "7": (0,4,7,10), "m7": (0,3,7,10), "maj7": (0,4,7,11), "m9": (0,3,7,10,14), "maj9": (0,4,7,11,14), "9": (0,4,7,10,14), "13": (0,4,10,14,21), "sus": (0,5,7), "7sus": (0,5,7,10), "6": (0,4,7,9), "m6": (0,3,7,9), "add9": (0,4,7,14), "madd9": (0,3,7,14), "dim": (0,3,6), "5": (0,7), "7#5": (0,4,8,10), "maj7#11": (0,4,7,11,18), "mmaj7": (0,3,7,11)}
def chord(c):   # "Bbmaj7/D" -> bass pitch class, chord pitch classes
    c, _, b = c.partition("/"); m = re.match(r"([A-G][#b]?)(.*)", c); r = NAMES[m[1][0]] + m[1].count("#") - m[1].count("b"); bass = r if not b else NAMES[b[0]] + b.count("#") - b[1:].count("b"); return bass % 12, [(r + i) % 12 for i in QUAL[m[2]]]
def voiced(cs, centre=60, n=4):   # each chord as close as possible to the one before it
    out, last = [], None
    for c in cs:
        pcs = chord(c)[1]; pcs = pcs if len(pcs) <= n else [p for i, p in enumerate(pcs) if i not in ((2,) if len(pcs) - n == 1 else (0, 2))]; best = None
        for inv in range(len(pcs)):
            for o in (-1, 0, 1):
                v, p = [], centre + o * 12 + (pcs[inv] - centre) % 12 - 6
                for k in range(n):
                    q = pcs[(inv + k) % len(pcs)]; p += (q - p) % 12 if k == 0 else ((q - p) % 12 or 12); v.append(p)
                cost = abs(np.mean(v) - centre) * (.6 if last else 1) + (sum(abs(a - b) for a, b in zip(v, last)) * .5 if last else 0)
                if best is None or cost < best[0]: best = (cost, v)
        last = best[1]; out.append(last)
    return out
def low(c, base=36): b = chord(c)[0]; return base + (b - base) % 12
class Part:
    def __init__(s, song, prog, vol=0, pan=0, rev=.2, stem=0, drum=False, hp=0, lp=0, loose=.006, swell=None, wide=0, bank=0): s.__dict__.update(locals()); s.n = []
    def play(s, notes, at=0, vel=84, hold=.96, up=0, accent=None):
        for i, (t, d, p) in enumerate(notes): s.n.append((at + t, max(.05, d * hold), p + up, vel + (accent[i % len(accent)] if accent else 0)))
        return s
class Song:
    def __init__(s, name, bpm, bars, beats=4, swing=0, loud=-17, loop=True, tail=0): s.__dict__.update(locals()); s.parts = []; s.seed = sum(map(ord, name))
    def part(s, prog, **k): p = Part(s, prog, **k); s.parts.append(p); return p
    def kit(s, prog=0, **k): return s.part(prog, drum=True, **k)
    def grid(s, part, pat, bars, step=.25):   # {36: "x...x..."}: x hit, X loud, o soft, g ghost
        V = {"X": 118, "x": 100, "o": 74, "g": 44}
        for b in bars:
            for note, row in pat.items():
                for i, ch in enumerate(row):
                    if ch in V: part.n.append((b * s.beats + i * step, .2, note, V[ch]))
_L = None
def lib():
    global _L
    if _L is None:
        _L = C.CDLL("libfluidsynth.so.3")
        for f in ("new_fluid_settings", "new_fluid_synth"): getattr(_L, f).restype = C.c_void_p
        _L.new_fluid_synth.argtypes = [C.c_void_p]; _L.fluid_settings_setnum.argtypes = [C.c_void_p, C.c_char_p, C.c_double]; _L.fluid_settings_setint.argtypes = [C.c_void_p, C.c_char_p, C.c_int]
        _L.fluid_synth_sfload.argtypes = [C.c_void_p, C.c_char_p, C.c_int]; _L.fluid_synth_program_select.argtypes = [C.c_void_p] + [C.c_int] * 4
        _L.fluid_synth_noteon.argtypes = [C.c_void_p] + [C.c_int] * 3; _L.fluid_synth_noteoff.argtypes = [C.c_void_p] + [C.c_int] * 2; _L.fluid_synth_write_float.argtypes = [C.c_void_p, C.c_int, C.c_void_p, C.c_int, C.c_int, C.c_void_p, C.c_int, C.c_int]; _L.fluid_synth_all_sounds_off.argtypes = [C.c_void_p, C.c_int]; _L.fluid_set_log_function.argtypes = [C.c_int, C.c_void_p, C.c_void_p]
        for i in range(5): _L.fluid_set_log_function(i, None, None)
    return _L
_S = None
def synth():
    global _S
    if _S is None:
        L = lib(); st = L.new_fluid_settings(); L.fluid_settings_setnum(st, b"synth.sample-rate", SR); L.fluid_settings_setnum(st, b"synth.gain", .5)
        for k in (b"synth.reverb.active", b"synth.chorus.active"): L.fluid_settings_setint(st, k, 0)
        L.fluid_settings_setint(st, b"synth.dynamic-sample-loading", 1); L.fluid_settings_setint(st, b"synth.polyphony", 128); s = L.new_fluid_synth(st); f = L.fluid_synth_sfload(s, SF.encode(), 0)
        if f < 0: sys.exit("no soundfont at " + SF)
        _S = (s, f)
    return _S
def played(p, song, rng):
    L = lib(); s, f = synth(); ch = 9 if p.drum else 0; L.fluid_synth_all_sounds_off(s, -1); L.fluid_synth_program_select(s, ch, f, 128 if p.drum else p.bank, p.prog)
    spb = 60 / song.bpm; total = song.bars * song.beats * spb; ev = []
    for t, d, n, v in p.n:
        if song.swing and abs(t * 2 % 1) > .4 and abs(t * 4 % 1) < .01: t += song.swing * .25
        a = max(0, t * spb + rng.normal(0, p.loose)); ev.append((a, 1, n, int(np.clip(v + rng.normal(0, 5), 12, 127)))); ev.append((a + d * spb, 0, n, 0))
    ev.sort(key=lambda e: (e[0], e[1])); N = int((total + 6) * SR); l, r = np.zeros(N, np.float32), np.zeros(N, np.float32); at = 0
    def run(to):
        nonlocal at
        to = min(N, to)
        if to > at: L.fluid_synth_write_float(s, to - at, l.ctypes.data + at * 4, 0, 1, r.ctypes.data + at * 4, 0, 1); at = to
    for t, on, n, v in ev:
        run(int(t * SR)); (L.fluid_synth_noteon(s, ch, n, v) if on else L.fluid_synth_noteoff(s, ch, n))
    run(N); return np.stack([l, r])
def filt(X, freqs, hp, lp):
    g = np.ones_like(freqs)
    if hp: g = g / np.sqrt(1 + (hp / np.maximum(freqs, 1)) ** 4)
    if lp: g = g / np.sqrt(1 + (freqs / lp) ** 4)
    return X * g
def room(n, sec=2.2, seed=1):   # a plain hall: thinning, darkening noise, different in each ear
    r = np.random.default_rng(seed); m = min(n, int(sec * SR)); t = np.arange(m) / SR; h = np.zeros((2, n), np.float32)
    for c in range(2):
        x = r.normal(size=m).astype(np.float32); hi = np.convolve(x, np.ones(3) / 3, "same"); lo = np.convolve(x, np.ones(14) / 14, "same") * 2.2; y = hi * np.exp(-t * 6.9 / (sec * .45)) * .6 + lo * np.exp(-t * 6.9 / sec); y[:int(.018 * SR)] = 0
        for d, a in ((.011 + .004 * c, .5), (.023 - .005 * c, .4), (.037 + .006 * c, .3)): y[int(d * SR)] += a * 6
        h[c, :m] = y / np.sqrt((y ** 2).sum())
    return h
def mix(song):
    rng = np.random.default_rng(song.seed); n = int(round(song.bars * song.beats * 60 / song.bpm * SR / 512)) * 512; n += 0 if song.loop else int(song.tail * SR)
    stems = {}; F = np.fft.rfftfreq(n, 1 / SR).astype(np.float32); H = np.fft.rfft(room(n), axis=1)
    for p in song.parts:
        if not p.n: continue
        x = played(p, song, rng); y = x[:, :n].copy(); rest = x[:, n:]; k = min(n, rest.shape[1])
        if song.loop: y[:, :k] += rest[:, :k]
        g = 10 ** (p.vol / 20); mid, side = (y[0] + y[1]) / 2, (y[0] - y[1]) / 2 * (.6 + p.wide); a = (p.pan + 1) * np.pi / 4; y = np.stack([(mid + side) * np.float32(np.cos(a) * 1.414 * g), (mid - side) * np.float32(np.sin(a) * 1.414 * g)])
        if p.swell: y *= (1 - p.swell[1] * (.5 + .5 * np.cos(2 * np.pi * np.arange(n) / SR * song.bpm / 60 / p.swell[0]))).astype(np.float32)
        if p.hp or p.lp: y = np.fft.irfft(filt(np.fft.rfft(y, axis=1), F, p.hp, p.lp).astype(np.complex64), n, axis=1).astype(np.float32)
        d, w = stems.setdefault(p.stem, [np.zeros((2, n), np.float32), np.zeros(n, np.float32)]); d += y; w += (y[0] + y[1]) * np.float32(p.rev * .65); del x, y
    for k, (d, w) in stems.items(): stems[k] = d + np.fft.irfft((np.fft.rfft(w) * np.minimum(np.float32(1), F / np.float32(220)) * H).astype(np.complex64), n, axis=1).astype(np.float32)
    keys = sorted(stems); del H; full = sum(stems.values()); K = np.fft.rfft(full, axis=1) * np.sqrt(1 / (1 + (60 / np.maximum(F, 1)) ** 4)) * (1 + .58 * (F > 1500)); w = np.fft.irfft(K, n, axis=1); lufs = -.7 + 10 * np.log10((w ** 2).mean(1).sum() + 1e-12); g = np.float32(10 ** ((song.loud - lufs) / 20)); del K, w
    e = np.sqrt(np.maximum(0, np.fft.irfft(np.fft.rfft((full ** 2).sum(0) * g * g) / (1 + 1j * F / 2.2), n))); c = np.minimum(1, (.30 / np.maximum(e, 1e-6)) ** .35).astype(np.float32); del e   # a light hand on the loud bars
    out = {k: np.tanh(stems[k] * g * c * .92) / .92 for k in keys}; peak = max(np.abs(sum(out.values())).max(), max(np.abs(v).max() for v in out.values()))
    if peak > .97: out = {k: v * .97 / peak for k, v in out.items()}
    return out, lufs + 20 * np.log10(g), peak
def save(song, where, q=3):
    out, loud, peak = mix(song); made = []
    for k, x in out.items():
        f = os.path.join(where, song.name + ("" if len(out) == 1 else "-" + "ab"[k]) + ".ogg"); subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(SR), "-ac", "2", "-i", "-", "-c:a", "libvorbis", "-q:a", str(q), "-map_metadata", "-1", "-fflags", "+bitexact", f], input=x.T.astype("<f4").tobytes(), check=True); made.append(f)
    print(f"{song.name:10s} {x.shape[1] / SR:6.1f} s  {loud:6.1f} LUFS  peak {peak:.2f}  " + " ".join(f"{os.path.getsize(f) // 1024} KB" for f in made), flush=True); return out
