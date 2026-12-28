"""Collects every spoken line from the game's own source, with the part and the mood: script.py > lines.json
The id is a hash of the speaker and the words, so a changed line simply has no voice until it is made again."""
import json, pathlib, re, sys
S = pathlib.Path(__file__).resolve().parent.parent / "src"; STR = r'"((?:[^"\\]|\\.)*)"'
NAME = dict(re.findall(r'(\w+)=(.+)', "ALEX=Alex\nPRIYA=Priya\nDEZ=Dez\nSAM=Sam Okoro\nJUNIE=Junie\nVOSS=Dr. Voss\nWEAVER=The Weaver\nGADFLY=Gadfly\nGLITCH=Glitch\nPARK=Mr Park\nHALE=Professor Hale\nILSE=Ilse\nTESS=Tess"))
PART = {v: k.lower() for k, v in NAME.items()} | {"Tess": "tess", "Sentry": "sentry", "A voice below": "junie", "Nia": "nia", "Someone": "sentry2"}
FIRST = {"alex": "dry", "priya": "calm", "dez": "up", "sam": "kind", "junie": "plain", "voss": "calm", "weaver": "soft", "gadfly": "flat", "glitch": "glee", "park": "weak", "hale": "guilt", "ilse": "tough", "nia": "phone", "tess": "plain", "sentry": "flat", "sentry2": "flat", "man": "call", "woman": "call", "gran": "call"}
# The start of a line, and the mood it wants when it isn't the part's usual one.
MOOD = {"tess": {"shout": "It's Alex! Everybody|I have to tell"}, "alex": {"shout": "No. No! Bring them", "soft": """I should have been quicker|I just stood there|They put her in a van|I couldn't pick|I wasn't good at it|No. No, no. Tess|He was very private|A tank burst in|I'm the contractor|I noticed one|...I never told|...Yes.|I promised a kid|I said it before I thought|I'm a person|I could see the building|Say the other|...I'll go.|Whose?|He counted them|The gloves fit|I was late|I'm him.|I didn't know what to say|...I'm sorry|Did you ask the students|Somebody should have|They'd already taken|I stayed.|She's safe.|Mr Park? Junie|I promised her|Yes. He's okay|He made you a bird|Sam's dead|I don't want to be next|What did Voss do|There are three more|I hope so|Yes.|Thank you. I should've|What if they say no|...It was your handwriting|Then you know what|You know what your problem|You spent so long|Then I'll take the stairs|I haven't broken a|I'll find all|I'll bring everybody|Nia. She's alive|He smashed up my ribs|Nobody leaves beans|It says 'Mum'|They were still here|So where are you|You never said you were|He'd already quit|The receipt's from|Not this one|You were trying to help|You were going to go|Glitch tried|One file|...That doesn't fix|They picked me|I'm not a subject|He ruined his good|They used a ruler|That took someone|Before me there|Alive. They're|They bought one too|Nobody's holding|Oh, E.|...So that's where|The three places|I thought I was lucky|Forty people stopped|Few relatives|They're all here|Junie's dad|Dreams. They're|You've got a list|He wears that|Tomas. He's|Canal Street. She|Eleven years|Both hands|A weaver. Some|He never came|Voss drew|Somebody held their|Whoever wrote|Somebody stood right|Forty-two people|Nobody fills|He kept a list|They're not hunting|Clever, broke|She was on Canal|Somebody wanted to hold|Three more of us|Nobody's asked for|Every twitch|Sam would've|Not great|I can see two|Time to be|Come on, legs|On my way|Someone down there drinks|Hello? I'm a friend|One person said no|I'm never letting""",
  "up": "Bug-Man.|You picked fly|Hang on. You had|It goes up and down|Stay there. I'm coming|That's the cleverest|Come with me|Yeah. I love it|Up. All the way|He's much better|He wrote me|Oh no. It's a good|So I can do that now|Okay. Okay! New plan"},
 "priya": {"worry": "You've stopped breathing|Alex? You're on|Come home. Keep|You missed dinner|Losing what|Alex, there are Sentries|Alex. You got sixty|...One.|Bring his things|All forty-two of them|Crane Three's|The door won't|Three more like|Are you scared|Good. Come home|Your face is"}, "dez": {"hurt": "My aunt's whole|That's why I'm calling|Find my aunt|I don't know how to feel|...You stayed|I kept you a chair|Then I can't|You stood across|Sorry works|Bring my aunt|...Don't promise|Tonight?|I'm serious|You robbed|The launderette on|Then go. And"},
 "voss": {"crack": "He's locked me out"}, "weaver": {"grief": "My hands had|My name was|You think it was|You read my file|Your power runs|'It still hurts|It still hurts"}, "gadfly": {"hurt": "It isn't only|My sister|Because you could|Or you're lying|You left a list|I did one more|They told me not|Get my sister|The bridge is|Nia's out|...It is a stupid"}, "glitch": {"small": "Hi. It's me. Don't|Because I can't fix|The hospital lifts|Nobody's asked me|I could switch|Okay! Okay. You"}, "junie": {"shout": "Hey! HEY!"}}
SAID = {"03:10": "three ten", "Mrs ": "Missus ", "Mr ": "Mister ", "Dr. ": "Doctor ", "HEY!": "Hey!", "'": "'"}   # how a word is spoken when it isn't how it is written
SHOW = {"FIGHT": "shout", "HURT": "shout", "LOW": "soft", "WON": "dry", "LAUNCH": "up", "ROAM": "dry", "KITE": "dry"}
CROWD = {"Thank you! Whoever": "woman", "Cheers, Bug-Man": "man", "You need a coat": "gran", "He did all": "man", "It's Bug-Man!": "woman", "Is that a moth": "man", "Look! He's up": "woman", "Mind the wash": "gran", "Get down from": "gran", "Love the ant": "woman", "Do a flip": "man", "He's shorter": "woman", "That's him!": "man", "Stay away": "woman", "I don't believe": "gran", "Murderer": "man"}
def ident(who, text):
    h = 2166136261
    for c in (who + "|" + text).encode(): h = ((h ^ c) * 16777619) & 0xffffffff
    return "%08x" % h
out = {}
def add(who, text, part=None, mood=None):
    text = text.replace('\\"', '"'); part = part or PART[who]
    if not re.search("[A-Za-z]", text): return
    if not mood:
        mood = FIRST[part]
        for m, starts in MOOD.get(part, {}).items():
            if any(text == s if s in ("Yes.", "Bug-Man.") else text.startswith(s) for s in starts.replace("\n", "").split("|")): mood = m
    say = text.strip("'")
    for a, b in SAID.items(): say = say.replace(a, b)
    say = re.sub(r"^\.\.\.", "", say).replace("...", ", ").replace(" ,", ",").strip(" ,"); say = say[0].upper() + say[1:]
    if say[-1] not in ".!?": say += "."
    out.setdefault(ident(who, text), dict(who=who, part=part, mood=mood, text=text, say=say))
story = (S / "story.cpp").read_text()
for c, t in re.findall(r"\{C_([A-Z]+), " + STR, story): add(NAME[c], t)
for f in ("game", "search", "missions", "indoors"):
    for w, t in re.findall(r"say\(" + STR + ", " + STR + r"\)", (S / f"{f}.cpp").read_text()): add(w, t)
    for a, b, t, u in re.findall(r'say\(wave == 1 \? ' + STR + " : " + STR + r", wave == 1 \? " + STR + " : " + STR, (S / f"{f}.cpp").read_text()): add(a, t); add(b, u)
    for a, t, u in re.findall(r"say\(" + STR + r", wave == 1 \? " + STR + " : " + STR, (S / f"{f}.cpp").read_text()): add(a, t); add(a, u)
    for a, c, t, u in re.findall(r"say\(" + STR + r", ([^\"?;]+?) \? " + STR + " : " + STR, (S / f"{f}.cpp").read_text()): # any other pair for one speaker
        if "wave" not in c: add(a, t); add(a, u)
for w, t in re.findall(r"\{" + STR + ", " + STR + r"\}\}", (S / "indoors.cpp").read_text()): add(w, t)   # said when a job is done
finds = (S / "finds.cpp").read_text(); head, body = finds.split("const std::vector<Find> FINDS")
for t in re.findall(STR + r", (?:NEED|EXTRA), ", body): add("Alex", t)
for q in re.findall(r"-?\d+, " + STR + r", \{[-\d.]+f?,", head): add("Alex", q)
for a, b in re.findall(r"\}, [012], " + STR + ", " + STR + r"\}\}", head): add("Alex", a); add("Alex", b)
for w, t in re.findall(r"\{\"(Sam Okoro|Nia|The Weaver|Someone)\", " + STR + r"\}", (S / "tapes.h").read_text()): add(w, t)
n = 0
for k, w, t in re.findall(r"\{BK_(\w+), " + STR + ", " + STR + r"\}", (S / "barks.cpp").read_text()):
    if w == "Passer-by": add(w, t, next(p for s, p in CROWD.items() if t.startswith(s)), "call")
    elif w == "Sentry": n += 1; add(w, t, ("sentry", "sentry2")[n % 2], "flat")
    else: add(w, t, None, SHOW.get(k))
json.dump(out, sys.stdout, indent=0, ensure_ascii=False)
