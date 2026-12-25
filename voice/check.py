"""Small measurements used to choose between takes."""
import re, numpy as np
WORDS = {"0310": "three ten", "310": "three ten", "3:10": "three ten", "42": "forty two", "21": "twenty one", "41": "forty one", "40": "forty", "410": "four hundred and ten", "mr": "mister", "mrs": "missus", "okay": "ok", "colour": "color", "mum": "mom", "alright": "all right"}
def plain(s):
    s = re.sub(r"[^a-z0-9: ]", " ", s.lower().replace("'", "").replace("-", " ")); s = " ".join(WORDS.get(w.strip(":"), w.strip(":")) for w in s.split()); return s.split()
def wer(a, b):
    a, b = plain(a), plain(b); d = list(range(len(b) + 1))
    for i, x in enumerate(a, 1):
        p, d[0] = d[0], i
        for j, y in enumerate(b, 1): p, d[j] = d[j], min(d[j] + 1, d[j-1] + 1, p + (x != y))
    return d[-1] / max(1, len(a))
def heard(asr, x, sr, text):
    n = int(len(x) * 16000 / sr); y = np.interp(np.arange(n) * sr / 16000, np.arange(len(x)), x).astype(np.float32)
    said = " ".join(s.text.strip() for s in asr.transcribe(np.concatenate([np.zeros(4800, np.float32), y, np.zeros(8000, np.float32)]), language="en", beam_size=5, condition_on_previous_text=False)[0]); return wer(text, said), said
def trim(x, sr, floor=.012, lead=.03, tail=.14):
    n = sr // 100; e = np.array([np.sqrt((x[i:i+n] ** 2).mean()) for i in range(0, max(1, len(x) - n), n)]); on = np.where(e > floor * max(1e-6, np.abs(x).max()) * 2)[0]
    if len(on) == 0: return x
    a, b = max(0, on[0] * n - int(lead * sr)), min(len(x), (on[-1] + 1) * n + int(tail * sr)); y = x[a:b].copy(); k = min(len(y) // 2, int(.012 * sr)); y[:k] *= np.linspace(0, 1, k); k = min(len(y) // 2, int(.06 * sr)); y[-k:] *= np.linspace(1, 0, k); return y
def pitch(x, sr):   # middle pitch in Hz, and how far it moves in semitones
    n, out = int(.045 * sr), []
    for i in range(0, len(x) - 2 * n, int(.02 * sr)):
        w = x[i:i + 2 * n] - x[i:i + 2 * n].mean()
        if np.sqrt((w ** 2).mean()) < .02: continue
        c = np.fft.irfft(np.abs(np.fft.rfft(w * np.hanning(len(w)), 4 * n)) ** 2)[:n * 2]; lo, hi = int(sr / 420), int(sr / 65); k = lo + int(c[lo:hi].argmax())
        if c[k] > .42 * c[0]: out.append(sr / k)
    if len(out) < 5: return 0., 0.
    p = np.percentile(out, [50, 10, 90]); return float(p[0]), float(12 * np.log2(p[2] / p[1]))
