"""Design a voice for each part and pick the take that sounds most like its description: audition.py OUT PART...
For each mood it makes several takes, throws away any that a speech recogniser can't follow, and keeps the moods that sound like one person."""
import sys, json, time, gc, re, pathlib, numpy as np, torch, soundfile as sf
from cast import CAST
from qwen_tts import Qwen3TTSModel
from faster_whisper import WhisperModel
from check import heard, pitch, trim
out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True); torch.set_num_threads(4); TAKES = 4
load = lambda n: Qwen3TTSModel.from_pretrained("Qwen/Qwen3-TTS-12Hz-1.7B-" + n, device_map="cpu", dtype=torch.float32)
t0 = time.time(); m = load("VoiceDesign"); print("loaded", round(time.time() - t0), "s", flush=True); made = []
for who in sys.argv[2:]:
    base, moods = CAST[who]
    for mood, (how, text) in moods.items():
        t = time.time(); torch.manual_seed(sum(map(ord, who + mood)) + 7)
        w, sr = m.generate_voice_design(text=[text] * TAKES, language=["English"] * TAKES, instruct=[base + " " + how] * TAKES, max_new_tokens=int(12.5 * (len(text) / 11 + 5)))
        for k, x in enumerate(w): x = trim(np.asarray(x, dtype=np.float32), sr); made.append(dict(who=who, mood=mood, k=k, text=text, x=x, sr=sr))
        print(who, mood, "audio", round(sum(len(x) for x in w) / sr, 1), "s in", round(time.time() - t), "s", flush=True)
del m; gc.collect(); asr = WhisperModel("small.en", device="cpu", compute_type="int8", cpu_threads=4)
for q in made: q["err"], q["said"] = heard(asr, q["x"], q["sr"], q["text"]); q["hz"], q["span"] = pitch(q["x"], q["sr"]); q["sec"] = len(q["x"]) / q["sr"]
m = load("Base")
for q in made:
    p = m.create_voice_clone_prompt(ref_audio=(q["x"], q["sr"]), ref_text=q["text"])[0]; e = p.ref_spk_embedding.float().flatten().numpy(); q["e"] = e / np.linalg.norm(e)
pick = {}
for who in sys.argv[2:]:   # the first mood sets the voice; the others follow the take nearest to it
    mine = [q for q in made if q["who"] == who]; moods = list(CAST[who][1]); best = None
    good = lambda mood: [q for q in mine if q["mood"] == mood and q["err"] < .12] or sorted((q for q in mine if q["mood"] == mood), key=lambda q: q["err"])[:1]
    for a in good(moods[0]):
        rest = [max(good(o), key=lambda q: float(q["e"] @ a["e"]) - q["err"]) for o in moods[1:]]; score = sum(float(q["e"] @ a["e"]) - q["err"] for q in rest) - a["err"]
        if best is None or score > best[0]: best = (score, [a] + rest)
    for q in best[1]:
        f = f"{who}-{q['mood']}"; sf.write(out / (f + ".flac"), q["x"], q["sr"]); pick[f] = dict(text=q["text"], hz=round(q["hz"]), span=round(q["span"], 1), sec=round(q["sec"], 1), err=round(q["err"], 3), like=round(float(q["e"] @ best[1][0]["e"]), 3), said=q["said"])
        print(f, {k: v for k, v in pick[f].items() if k != "text"}, flush=True)
    for q in mine: sf.write(out / f"all-{who}-{q['mood']}-{q['k']}.flac", q["x"], q["sr"])
(out / f"pick-{sys.argv[2]}.json").write_text(json.dumps(pick, indent=1)); print("total", round(time.time() - t0), "s")
