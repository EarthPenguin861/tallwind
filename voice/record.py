"""Speaks the script with the chosen voices: record.py OUT SHARD SHARDS. Two takes of every line; the clearest is kept, and a bad line gets another try."""
import sys, json, time, pathlib, numpy as np, torch, soundfile as sf
from cast import CAST
from qwen_tts import Qwen3TTSModel
from faster_whisper import WhisperModel
from check import heard, trim
here = pathlib.Path(__file__).parent; out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True); shard, shards = int(sys.argv[2]), int(sys.argv[3]); torch.set_num_threads(4)
lines = json.loads((here / "lines.json").read_text()); todo = here / "todo.json"; lines = {i: lines[i] for i in json.loads(todo.read_text())} if todo.exists() else lines; order = sorted(lines, key=lambda i: (lines[i]["part"], lines[i]["mood"], len(lines[i]["say"]))); B = 6
batches = []; cur = []
for i in order:
    k = (lines[i]["part"], lines[i]["mood"])
    if cur and (len(cur) == B or k != cur[0][0]): batches.append(cur); cur = []
    cur.append((k, i))
batches.append(cur); batches.sort(key=lambda b: -sum(len(lines[i]["say"]) + 15 for _, i in b)); mine = batches[shard::shards]
t0 = time.time(); m = Qwen3TTSModel.from_pretrained("Qwen/Qwen3-TTS-12Hz-1.7B-Base", device_map="cpu", dtype=torch.float32); asr = WhisperModel("small.en", device="cpu", compute_type="int8", cpu_threads=4); prompts = {}; report = {}
def prompt(k):
    if k not in prompts: x, sr = sf.read(here / "refs" / f"{k[0]}-{k[1]}.flac", dtype="float32"); prompts[k] = m.create_voice_clone_prompt(ref_audio=(x, sr), ref_text=CAST[k[0]][1][k[1]][1])[0]
    return prompts[k]
def score(x, sr, text):
    err, said = heard(asr, x, sr, text); sec = len(x) / sr; want = len(text) / 15 + .35; pace = abs(np.log(max(sec, .05) / want)); return err + max(0, pace - .45) * .5, err, said, sec
best = {}
def speak(k, ids, seed):
    texts = [lines[i]["say"] for i in ids]; torch.manual_seed(seed); w, sr = m.generate_voice_clone(text=texts, language=["English"] * len(ids), voice_clone_prompt=[prompt(k)] * len(ids), max_new_tokens=int(12.5 * (max(map(len, texts)) / 9 + 3)))
    for i, x, t in zip(ids, w, texts):
        x = trim(np.asarray(x, dtype=np.float32), sr); s = score(x, sr, t)
        if i not in best or s[0] < best[i][0][0]: best[i] = (s, x, sr)
for n, b in enumerate(mine):
    k, ids = b[0][0], [i for _, i in b]
    for take in range(2): speak(k, ids, 1000 * take + n)
    for take in range(2, 5):
        bad = [i for i in ids if best[i][0][0] > .12]
        if bad: speak(k, bad, 1000 * take + n)
    for i in ids: s, x, sr = best[i]; sf.write(out / f"{i}.flac", x, sr); report[i] = dict(err=round(s[1], 3), score=round(s[0], 3), sec=round(s[3], 2), said=s[2], text=lines[i]["say"], part=k[0], mood=k[1])
    (out / f"report-{shard}.json").write_text(json.dumps(report, indent=0)); print(f"{n + 1}/{len(mine)}", *k, round(time.time() - t0), "s", "worst", round(max(best[i][0][0] for i in ids), 2), flush=True)
