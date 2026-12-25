"""Level the chosen takes and pack them for the game: pack.py RECORDINGS_DIR OUT.bin
VOX1, a count, then (id, offset, length, milliseconds) for each line, then the Ogg files."""
import sys, json, struct, subprocess, pathlib, numpy as np
from concurrent.futures import ThreadPoolExecutor
src, out = pathlib.Path(sys.argv[1]), sys.argv[2]; lines = json.loads((pathlib.Path(__file__).parent / "lines.json").read_text()); SR = 44100
LOUD = {"shout": -17, "call": -18, "up": -18.5, "soft": -20.5, "grief": -20, "small": -20.5, "weak": -20.5}
def one(i):
    f = next(iter(sorted(src.rglob(f"{i}.flac"))), None)
    if not f: return i, None, 0
    x = np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", f, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True, check=True).stdout, "<f4").copy()
    F = np.fft.rfftfreq(len(x), 1 / SR); x = np.fft.irfft(np.fft.rfft(x) / np.sqrt(1 + (75 / np.maximum(F, 1)) ** 6), len(x)); n = SR // 20; e = np.array([np.sqrt((x[a:a + n] ** 2).mean()) for a in range(0, len(x), n)]); e = e[e > e.max() * .1]; g = 10 ** (LOUD.get(lines[i]["mood"], -19) / 20) / np.sqrt((e ** 2).mean())
    x = x * g; x = np.where(np.abs(x) > .7, np.sign(x) * (.7 + .27 * np.tanh((np.abs(x) - .7) / .27)), x)
    ogg = subprocess.run(["ffmpeg", "-v", "error", "-f", "f32le", "-ar", str(SR), "-ac", "1", "-i", "-", "-c:a", "libvorbis", "-q:a", "2", "-map_metadata", "-1", "-fflags", "+bitexact", "-f", "ogg", "-"], input=x.astype("<f4").tobytes(), capture_output=True, check=True).stdout; return i, ogg, len(x) / SR
with ThreadPoolExecutor(3) as p: done = [d for d in p.map(one, sorted(lines)) if d[1]]
at = 8 + 16 * len(done); head = b"VOX1" + struct.pack("<I", len(done))
for i, ogg, sec in done: head += struct.pack("<IIII", int(i, 16), at, len(ogg), int(sec * 1000)); at += len(ogg)
pathlib.Path(out).write_bytes(head + b"".join(d[1] for d in done)); print(len(done), "of", len(lines), "lines,", round(sum(d[2] for d in done) / 60, 1), "minutes,", at // 1024, "KB"); [print("missing", lines[i]) for i in lines if i not in {d[0] for d in done}]
