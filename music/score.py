"""The music of Bug-Man, all of it written for this game. score.py OUT [NAME...] plays it into Ogg files.
Alex's tune falls three steps and then leaps. The Weaver's climbs and then drops. Sam's is a waltz he might have hummed at work."""
import sys
from band import *
HOOK = "A4:.5 G4:.5 D4:1.5 r:.5 F4:.5 E4:.5 | C5:2.5 B4:.5 A4:1 | G4:.5 A4:.5 B4:1.5 r:.5 A4:.5 G4:.5 | D5:3 C5:.5 A4:.5 | A4:.5 G4:.5 D4:1.5 r:.5 F4:.5 E4:.5 | C5:1.5 D5:.5 E5:1 F5:1 | E5:.5 D5:.5 Bb4:1.5 r:.5 C5:.5 D5:.5 | E5:2 D5:1 C#5:1"
HOOK_CH = ["Dm9", "Am7", "G9", "Bbmaj7", "Dm9", "Fmaj7", "Gm9", "A7sus"]
SUN = "C5:.5 Bb4:.5 F4:1.5 r:.5 A4:.5 G4:.5 | E5:2.5 D5:.5 C5:1 | Bb4:.5 C5:.5 D5:1.5 r:.5 C5:.5 Bb4:.5 | F5:3 E5:.5 C5:.5 | C5:.5 Bb4:.5 F4:1.5 r:.5 A4:.5 G4:.5 | E5:1.5 F5:.5 G5:1 A5:1 | G5:.5 F5:.5 D5:1.5 r:.5 E5:.5 F5:.5 | G5:2 F5:1 E5:1"
SUN_CH = ["Fadd9", "C/E", "Bbmaj7", "Dm7", "Fmaj9", "C/E", "Gm9", "C7sus"]
LOOM = "D4:1 Eb4:1 A4:2 | F4:1 G4:1 Bb3:2 | A3:1 Bb3:1 F4:2 | E4:2 C#4:2"
LOOM_CH = ["Dm", "Gm/Bb", "Bbmaj7/A", "A7"]
SAM = "C5:2 A4:1 | F4:2 G4:1 | A4:1.5 Bb4:.5 A4:1 | G4:3 | C5:2 A4:1 | D5:2 C5:1 | Bb4:1 A4:1 G4:1 | F4:3 | D5:2 C5:1 | D5:1 E5:1 F5:1 | E5:2 C5:1 | A4:3 | Bb4:2 A4:1 | G4:2 D5:1 | C5:1.5 Bb4:.5 E4:1 | F4:3"
SAM_CH = ["F", "Dm7", "F/A", "C", "F", "Bbmaj7", "Gm7", "F", "Bbmaj7", "Bb6", "Am7", "Dm7", "Gm7", "Gm9", "C7", "F"]
A, B = 0, 1

def pads(p, cs, at=0, bars=1, beats=4, centre=60, n=4, vel=66, up=0):
    for i, v in enumerate(voiced(cs, centre, n)): p.play([(0, bars * beats, q + up) for q in v], (at + i * bars) * beats, vel, 1.02)
def bassline(p, cs, pat, at=0, bars=1, beats=4, base=33, vel=92):   # pat: (beat, length, step), step r root, f fifth, o octave, a approach to the next chord
    for i, c in enumerate(cs):
        r = low(c, base); nx = low(cs[(i + 1) % len(cs)], base)
        for b in range(bars):
            for t, d, k in pat:
                n = {"r": r, "f": r + 7 if (r + 7) - base < 16 else r - 5, "o": r + 12, "a": (nx - 1 if nx > r else nx + 1) if b == bars - 1 else r + 7}[k]; p.play([(t, d, n)], (at + i * bars + b) * beats, vel)
def arp(p, cs, steps, step=.5, at=0, bars=1, beats=4, centre=67, n=4, vel=72, hold=1.6, accent=None):   # steps: index into the chord, -1 rests; 4 and up is an octave higher
    for i, v in enumerate(voiced(cs, centre, n)):
        for b in range(bars): p.play([(k * step, step, v[s % n] + 12 * (s // n)) for k, s in enumerate(steps[: int(beats / step)]) if s >= 0], (at + i * bars + b) * beats, vel, hold, accent=accent)
def comp(p, cs, hits, at=0, beats=4, centre=62, n=4, vel=74):
    for i, v in enumerate(voiced(cs, centre, n)): p.play([(t, d, q) for t, d in hits for q in v], (at + i) * beats, vel)
def fill(s, k, bar, kind=0):
    for t, n, v in ([(2, 38, 78), (2.5, 45, 88), (2.75, 45, 80), (3, 43, 94), (3.25, 43, 84), (3.5, 41, 102), (3.75, 38, 92)], [(3, 38, 88), (3.25, 38, 66), (3.5, 38, 96), (3.75, 36, 100)])[kind]: k.n.append((bar * s.beats + t, .2, n, v))

def title():
    s = Song("title", 78, 24, loud=-19); cs = ["Dm9", "Dm9", "Bbmaj7", "Bbmaj7", "Fmaj7", "C/E", "Gm9", "A7sus"]
    pads(s.part(48, vol=-7, rev=.5, swell=(8, .35)), cs + HOOK_CH + cs[:7] + ["A7"], centre=58); pads(s.part(89, vol=-9, rev=.4, lp=2600), cs + HOOK_CH + cs[:7] + ["A7"], centre=62, n=3)
    p = s.part(0, vol=1, rev=.4, pan=-.1); arp(p, cs, [0, 2, 4, 2, 5, 4, 2, 1], .5, 0, centre=60, vel=54, hold=2.4); p.play(tune(HOOK), 32, 78, 1.1); arp(p, HOOK_CH, [0, 2, 3, 2, 0, 2, 3, 2], .5, 8, centre=50, vel=48, hold=2); arp(p, cs, [0, 2, 4, 2, 5, 4, 2, 1], .5, 16, centre=60, vel=52, hold=2.4)
    v = s.part(42, vol=-2, rev=.5, pan=.2); v.play(tune("D3:4 | r:4 | F3:3 E3:1 | D3:4 | A3:4 | G3:3 E3:1 | Bb3:2 A3:2 | E3:2 G3:2"), 0, 66); v.play(tune("A3:.5 G3:.5 D3:3 | r:4 | F3:3 G3:1 | A3:4 | C4:3 A3:1 | G3:4 | Bb3:2 A3:2 | E3:2 C#3:2"), 64, 72)
    h = s.part(60, vol=-4, rev=.6, pan=.35, lp=3200); h.play(tune("r:4 | r:4 | D4:4 | F4:4 | r:4 | C4:4 | Bb3:4 | A3:4"), 32, 70); f = s.part(73, vol=-6, rev=.6, pan=-.35); f.play(tune("r:2 A5:.5 G5:.5 D5:5 r:12 E5:1 F5:1 G5:2 A5:4 r:4"), 64, 66)
    b = s.part(43, vol=-3, rev=.25); bassline(b, cs + HOOK_CH + cs, [(0, 3.9, "r")], base=33, vel=70); k = s.kit(48, vol=-9, rev=.6)
    for i in range(8, 24): k.play([(0, .3, 36)], i * 4, 58)
    return s
def day():
    s = Song("day", 100, 48, loud=-18); intro = ["Dm9", "Dm9", "Fmaj7", "C/E", "G9", "G9", "Bbmaj7", "C6"]; mid = ["Bbmaj9", "C6", "Dm9", "F/A", "Bbmaj9", "C6", "Am7", "Dm9", "Gm9", "C6", "Fmaj9", "Bbmaj7", "Gm9", "Am7", "Bbmaj7", "C7sus"]; cs = intro * 2 + HOOK_CH * 2 + mid
    e = s.part(4, vol=-3, rev=.25, pan=-.2, stem=A); comp(e, cs, [(0, 1.2), (1.5, .4), (2.75, 1.1)], vel=62); pads(s.part(89, vol=-10, rev=.4, stem=A, lp=3000), cs, centre=60, n=3)
    g = s.part(25, vol=-5, rev=.2, pan=.4, stem=A); arp(g, cs, [0, 3, 1, 2, 4, 2, 3, 1, 0, 3, 1, 2, 5, 3, 2, 1], .25, centre=57, vel=58, hold=2.2, accent=[14, 0, 0, 4]); m = s.part(12, vol=-6, rev=.3, pan=-.45, stem=A)
    for i in range(0, 16, 4): m.play(tune("r:.5 A4:.25 D5:.25 r:.5 F5:.25 E5:.25 r:1 D5:.5 r:.5 | r:.5 A4:.25 C5:.25 r:2.5 A4:.5"), i * 4, 70)
    t = s.part(27, vol=-3, rev=.35, pan=.15, stem=A); t.play(tune(HOOK), 64, 80); f = s.part(73, vol=-5, rev=.4, pan=-.15, stem=A); f.play(tune(HOOK), 96, 70, up=12); t.play(tune(HOOK), 96, 62)
    t.play(tune("D5:3 F5:1 | E5:2 C5:2 | A4:4 | r:1 A4:1 C5:1 D5:1 | F5:3 D5:1 | E5:2 G5:2 | E5:4 | D5:3 r:1 | Bb4:2 D5:2 | E5:2 D5:1 C5:1 | A4:3 C5:1 | D5:4 | F5:2 G5:2 | E5:2 C5:2 | D5:4 | r:2 G4:1 A4:1"), 128, 74)
    b = s.part(33, vol=0, rev=.05, stem=B); bassline(b, cs, [(0, .7, "r"), (.75, .2, "r"), (1.5, .4, "o"), (2.25, .2, "r"), (2.5, .6, "f"), (3.5, .4, "a")], base=31); k = s.kit(8, vol=-3, rev=.12, stem=B)
    s.grid(k, {36: "x.....x..x......", 38: "....x..g.g..x...", 42: "x.o.x.oox.o.x.o."}, [i for i in range(48) if i % 8 < 7]); s.grid(k, {36: "x.....x.........", 38: "....x..g", 42: "x.o.x.o.", 46: "......x."}, [i for i in range(48) if i % 8 == 7]); [fill(s, k, i, i // 8 % 2) for i in range(7, 48, 8)]; [k.play([(0, 1, 49)], i * 4, 84) for i in (0, 16, 24, 32)]; s.grid(s.kit(8, vol=-11, rev=.15, pan=.3, stem=B), {82: "xoooxoooxoooxooo"}, range(48))
    st = s.part(48, vol=-5, rev=.4, stem=B); st.play(tune(HOOK), 64, 74, up=0); st.play(tune(HOOK), 96, 84, up=12); pads(st, mid, 32, centre=67, n=3, vel=64); hn = s.part(60, vol=-6, rev=.45, pan=.3, stem=B); hn.play(tune("D4:4 | E4:4 | D4:4 | F4:4 | F4:4 | A4:4 | Bb4:4 | A4:4"), 96, 78)
    return s
def night():
    s = Song("night", 84, 40, loud=-19, swing=.55); a = ["Dm9", "G13", "Dm9", "G13", "Bbmaj9", "Am7", "Gm9", "A7#5"]; c = ["Gm9", "C13", "Fmaj9", "Bbmaj7", "Gm9", "A7#5", "Dm9", "Dm9"]; cs = a + HOOK_CH[:7] + ["A7#5"] + c + a + HOOK_CH[:7] + ["A7#5"]
    v = s.part(11, vol=-1, rev=.45, pan=-.25, stem=A); comp(v, cs, [(0, 3.4)], centre=62, vel=54); v.play(tune("r:2 A5:.5 E5:.5 r:1 | r:8 | r:4 | r:1 F5:.5 D5:.5 A4:2 | r:4 | r:2 G4:1 A4:1"), 0, 58)
    r = s.part(4, vol=-6, rev=.3, pan=.3, stem=A); comp(r, cs, [(1.5, .5), (3, .8)], centre=58, vel=52); b = s.part(32, vol=2, rev=.12, stem=A); bassline(b, cs, [(0, 1.4, "r"), (1.5, .4, "r"), (2, 1, "f"), (3, .9, "a")], base=31, vel=82)
    t = s.part(59, vol=-3, rev=.5, pan=.1, stem=A, lp=4200); t.play(tune(HOOK), 32, 70, 1); t.play(tune("Bb4:1.5 A4:.5 G4:1 D4:1 | E4:3 G4:1 | A4:1.5 G4:.5 E4:1 C4:1 | D4:4 | Bb4:1.5 C5:.5 D5:2 | C#5:2 F4:2 | A4:4 | r:4"), 64, 68); fl = s.part(66, vol=-6, rev=.45, pan=-.1, stem=A, lp=4500); fl.play(tune(HOOK), 128, 68)
    k = s.kit(40, vol=-2, rev=.25, stem=A); s.grid(k, {42: "x..ox..ox..ox..o", 38: "o.g.o.g.o.g.o.g."}, range(40)); s.grid(k, {36: "o.........o....."}, range(40))
    k2 = s.kit(8, vol=-4, rev=.15, stem=B); s.grid(k2, {36: "x......xx.......", 38: "....x.......x..g", 42: "x.xox.xox.xox.xo"}, range(40)); [fill(s, k2, i, 1) for i in (7, 15, 23, 31, 39)]; b2 = s.part(38, vol=-7, rev=.05, stem=B, lp=900); bassline(b2, cs, [(0, .7, "r"), (1.75, .2, "r"), (2, .7, "r"), (3.5, .4, "o")], base=31)
    st = s.part(48, vol=-6, rev=.5, stem=B, swell=(8, .3)); pads(st, cs, centre=67, n=3, vel=68); st.play(tune(HOOK), 128, 80, up=12)
    return s
def fight():
    s = Song("fight", 126, 32, loud=-16); a = ["Dm", "Dm", "F", "G", "Dm", "Dm", "Bb", "A7"]; c = ["Bb", "C", "Dm", "Dm", "Gm", "C", "F", "A7"]; cs = a * 2 + ["Dm", "Am", "G", "Bb", "Dm", "F", "Gm", "A7"] + c
    g = s.part(29, vol=-6, rev=.1, pan=-.5, lp=5200); g2 = s.part(30, vol=-9, rev=.1, pan=.5, lp=4600)
    for q, up in ((g, 0), (g2, 0)):
        for i, ch in enumerate(cs): r = low(ch, 38); q.play([(t, d, n) for t, d in ((0, .4), (.75, .2), (1.5, .4), (2.25, .2), (2.5, .4), (3.25, .2), (3.5, .4)) for n in (r, r + 7)], i * 4, 92, .8)
    b = s.part(34, vol=1, rev=.03); bassline(b, cs, [(0, .45, "r"), (.75, .2, "r"), (1.5, .4, "r"), (2, .4, "o"), (2.5, .4, "r"), (3.25, .2, "r"), (3.5, .4, "a")], base=26, vel=104)
    k = s.kit(16, vol=0, rev=.12); s.grid(k, {36: "X..x..x...x..x..", 38: "....X..g....X..g", 42: "x.x.x.x.x.x.x.x."}, [i for i in range(32) if i % 8 < 7]); s.grid(k, {36: "X..x..x.", 38: "....X...", 42: "x.x.x.x."}, range(7, 32, 8)); [fill(s, k, i) for i in range(7, 32, 8)]; [k.play([(0, 1, 49)], i * 4, 104) for i in range(0, 32, 8)]
    st = s.part(48, vol=-4, rev=.25, pan=-.15); arp(st, cs, [0, 1, 2, 1, 3, 1, 2, 1] * 2, .25, centre=62, vel=80, hold=.7, accent=[20, 0, 6, 0]); br = s.part(61, vol=-3, rev=.3, pan=.2)
    for i in (0, 4, 8, 12): br.play(tune("D4+A4:.4 r:1.1 D4+A4:.4 r:2.1 | r:2.5 F4+C5:.4 G4+D5:.8 r:.3 | F4+C5:.4 r:1.1 F4+C5:.4 r:2.1 | G4+D5:.4 r:1.1 G4+B4:.4 r:.6 A4+D5:1.2 r:.3"), i * 4, 96)
    br.play(tune(HOOK), 64, 104); s.part(80, vol=-15, rev=.2, pan=-.3).play(tune(HOOK), 64, 80, up=12); br.play(tune("D5:2 F5:1.5 D5:.5 | E5:2 C5:2 | A4:3 D5:.5 E5:.5 | F5:4 | G5:2 F5:1 D5:1 | E5:2 G5:2 | A5:3 G5:.5 F5:.5 | E5:2 C#5:2"), 96, 100)
    s.grid(s.kit(48, vol=-5, rev=.4), {41: "x.....x.....x.x."}, range(16, 32)); return s
def chase():
    s = Song("chase", 152, 40, loud=-17); a = ["Dm", "Dm", "Bb", "C"]; cs = a * 4 + ["Gm", "Dm", "Bb", "A7"] * 2 + ["Dm", "Am", "G", "Bb", "Dm", "F", "Gm", "A7"] + a * 2
    st = s.part(48, vol=-1, rev=.2, pan=-.2); arp(st, cs, [0, 0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 2], .25, centre=62, vel=78, hold=.6, accent=[24, 0, 4, 0]); p = s.part(45, vol=-3, rev=.3, pan=.35); arp(p, cs, [0, -1, 2, 3, -1, 2, 1, -1], .5, centre=69, vel=84, hold=.5)
    b = s.part(38, vol=-3, rev=.05, lp=1400); bassline(b, cs, [(i * .5, .4, "r" if i % 4 != 3 else "o") for i in range(8)], base=26, vel=96); k = s.kit(8, vol=-1, rev=.12); s.grid(k, {36: "x.......x.x.....", 38: "....x..g.g..x..g", 42: "xoxoxoxoxoxoxoxo"}, [i for i in range(40) if i % 8 < 7]); s.grid(k, {36: "x.......", 38: "....x...", 42: "xoxoxoxo"}, range(7, 40, 8)); [fill(s, k, i) for i in range(7, 40, 8)]
    h = s.part(60, vol=-2, rev=.35, pan=.25); h.play(tune("r:16 D4:3 A3:1 | D4:4 | F4:3 D4:1 | E4:4 | r:16 A4:3 D4:1 | A4:4 | Bb4:3 G4:1 | G4:4"), 0, 88); h.play(tune("Bb4:4 | A4:4 | D5:3 Bb4:1 | C#5:4 | Bb4:3 D5:1 | A4:4 | D5:2 F5:2 | E5:4"), 64, 92); t = s.part(56, vol=-4, rev=.3, pan=-.05); t.play(tune(HOOK), 96, 92)
    s.grid(s.kit(48, vol=-4, rev=.4), {41: "x..x..x.x..x..x.", 43: "......o.......o."}, range(8, 40)); return s
def inside():
    s = Song("inside", 72, 32, loud=-22); cs = ["Dm9", "Dm9", "Bbmaj7", "Bbmaj7", "Gm9", "Gm9", "A7sus", "A7"] * 2 + ["Fmaj7", "Em7", "Dm9", "Dm9", "Bbmaj7", "Am7", "Gm9", "A7sus"] + ["Dm9", "Dm9", "Bbmaj7", "Bbmaj7", "Gm9", "Gm9", "A7sus", "A7"]
    pads(s.part(89, vol=-8, rev=.5, lp=1800), cs, centre=55, n=3, vel=58); pads(s.part(48, vol=-15, rev=.6, swell=(16, .7)), cs, centre=67, n=2, vel=48); c = s.part(8, vol=-4, rev=.55, pan=.3)
    for i in (0, 8, 24): c.play(tune("r:1 A5:.5 E5:.5 r:2 | r:3 F5:.5 D5:.5 | r:1.5 D5:.5 A5:2 | r:4 | r:1 D5:.5 G5:.5 r:2 | r:2 F5:.5 E5:.5 D5:1 | r:4 | r:1 C#5:.5 E5:.5 G5:2"), i * 4, 60)
    p = s.part(45, vol=-4, rev=.4, pan=-.3)
    for i, ch in enumerate(cs): r = low(ch, 38); p.play([(0, .4, r), (1.5, .3, r + 12)] + ([(3, .3, r + 7)] if i % 2 else []), i * 4, 70)
    q = s.part(71, vol=-4, rev=.45, pan=.05); q.play(tune("A4:1 G4:1 D4:2 | r:4 | F4:1 E4:1 D4:2 | r:4 | Bb3:1 D4:1 F4:2 | E4:1 D4:1 G4:2 | E4:4 | r:4"), 32, 64); q.play(tune("C5:3 A4:1 | B4:3 G4:1 | A4:4 | r:2 D4:1 E4:1 | F4:3 A4:1 | G4:2 E4:2 | D4:4 | E4:4"), 64, 66); v = s.part(11, vol=-10, rev=.6, pan=-.5); arp(v, cs[16:24], [0, -1, 2, -1, 3, -1, 2, -1], .5, 16, centre=72, vel=48, hold=3)
    k = s.kit(40, vol=-12, rev=.4); s.grid(k, {42: "o...g...o...g...", 37: "........o......."}, range(8, 32)); return s
def warm():
    s = Song("warm", 86, 24, loud=-20); cs = SUN_CH + ["Bbmaj7", "C/Bb", "Am7", "Dm7", "Gm9", "C7sus", "Fadd9", "Fadd9"] + SUN_CH
    g = s.part(24, vol=1, rev=.2, pan=-.25); arp(g, cs, [0, 2, 3, 2, 4, 3, 2, 1], .5, centre=57, vel=66, hold=2.2, accent=[12, 0, 0, 0]); g2 = s.part(25, vol=-7, rev=.2, pan=.4); arp(g2, cs, [-1, 3, -1, 2, -1, 3, 4, -1], .5, centre=62, vel=56, hold=1.6)
    r = s.part(4, vol=-4, rev=.3, pan=.15); comp(r, cs, [(0, 3.6)], centre=62, vel=50); bassline(s.part(32, vol=0, rev=.1), cs, [(0, 1.9, "r"), (2, 1.4, "f"), (3.5, .4, "a")], base=29, vel=74)
    w = s.part(73, vol=-5, rev=.35, pan=.05); w.play(tune(SUN), 0, 64); w.play(tune("D5:2 F5:2 | E5:3 D5:1 | C5:2 E5:2 | F5:4 | D5:1.5 C5:.5 Bb4:2 | C5:2 D5:1 E5:1 | F5:4 | r:4"), 32, 66); s.part(42, vol=-5, rev=.35, pan=-.1).play(tune(SUN), 64, 66, up=-12)
    s.grid(s.kit(40, vol=-10, rev=.2), {42: "o.g.o.g.o.g.o.g.", 37: "....o.......o..."}, range(8, 24)); return s
def dark():
    s = Song("dark", 60, 24, loud=-21); cs = (LOOM_CH + ["Dm", "Ebmaj7", "Gm", "A7sus"]) * 3
    pads(s.part(44, vol=-6, rev=.5, swell=(8, .5), lp=3000), cs, centre=53, n=3, vel=60); d = s.part(43, vol=0, rev=.3); bassline(d, cs, [(0, 3.95, "r")], base=26, vel=70); h = s.part(46, vol=-2, rev=.55, pan=.35); arp(h, cs, [0, 1, 2, 3, 4, 3, 2, 1], .5, centre=62, vel=52, hold=3)
    c = s.part(42, vol=1, rev=.45, pan=-.15); c.play(tune(LOOM), 32, 78, 1.02); c.play(tune("D3:2 F3:2 | G3:3 Eb3:1 | Bb3:2 A3:2 | E3:4"), 48, 74); q = s.part(71, vol=-4, rev=.5, pan=.1); q.play(tune(LOOM), 64, 66); q.play(tune("A4:2 F4:2 | G4:3 Bb4:1 | D5:2 C5:2 | A4:4"), 80, 62); ch = s.part(52, vol=-10, rev=.7, lp=2600); pads(ch, cs[16:], 16, centre=62, n=3, vel=54)
    k = s.kit(48, vol=-8, rev=.6); [k.play([(0, .5, 36)], i * 4, 62) for i in range(0, 24, 2)]; w = s.kit(0, vol=-16, rev=.5, pan=.4); s.grid(w, {76: "o...o...o...o.o."}, range(8, 24)); return s
def sad():
    s = Song("sad", 72, 48, beats=3, loud=-21); cs = SAM_CH * 3; p = s.part(0, vol=1, rev=.4, pan=-.08); p.play(tune(SAM), 0, 60, 1.05); p.play(tune(SAM), 96, 54, 1.05, up=12)
    for i, v in enumerate(voiced(cs, 55, 3)): p.play([(0, 2.8, low(cs[i], 36))] + [(1, 1.8, q) for q in v[:2]] + [(2, .9, v[2])], i * 3, 44, 1.05)
    st = s.part(49, vol=-7, rev=.5, swell=(6, .3)); pads(st, cs[16:], 16, beats=3, centre=60, n=3, vel=58); s.part(71, vol=-2, rev=.45, pan=.2).play(tune(SAM), 48, 62, 1.0); s.part(42, vol=-3, rev=.5, pan=-.25).play(tune("A3:3 | F3:3 | C4:3 | E3:3 | A3:3 | D4:3 | Bb3:2 G3:1 | A3:3 | D4:3 | Bb3:3 | C4:3 | F3:3 | D4:3 | Bb3:3 | G3:3 | A3:3"), 96, 62); return s
def gadfly():
    s = Song("gadfly", 148, 32, beats=3.5, loud=-16); a = ["Em", "Em", "F", "Em", "Em", "Em", "G", "F"]; cs = a * 2 + ["Am", "Am", "Em", "Em", "F", "F", "G", "F"] + a; b = s.part(34, vol=1, rev=.03)
    for i, c in enumerate(cs): r = low(c, 28); b.play([(0, .45, r), (.5, .2, r), (1, .45, r + 12), (1.5, .45, r), (2, .45, r + 7), (2.5, .2, r), (3, .4, r + 1 if i % 4 == 3 else r + 10)], i * 3.5, 104)
    g = s.part(28, vol=-3, rev=.12, pan=-.45); arp(g, cs, [0, 1, 0, 2, 0, 1, 3, 0, 2, 1, 0, 1, 2, 1], .25, beats=3.5, centre=62, vel=82, hold=.5, accent=[22, 0, 0, 0]); buzz = s.part(87, vol=-13, rev=.2, pan=.4, lp=3800)
    for i in (4, 12, 28): buzz.play([(k * .125, .12, 76 + (k % 2)) for k in range(24)], i * 3.5, 84)
    k = s.kit(16, vol=0, rev=.1); s.grid(k, {36: "X.x...x...x...", 38: "....X.....X..g", 42: "x.x.x.x.x.x.x."}, range(32)); [k.play([(0, 1, 49)], i * 3.5, 100) for i in range(0, 32, 8)]
    br = s.part(57, vol=-1, rev=.25, pan=.2); T = "E3+B3:.4 r:.6 E3+B3:.4 r:.6 F3+C4:1.2 r:.3 | r:3.5 | A3+E4:.4 r:.6 G3+D4:.9 r:1.6 | F3+C4:1.4 E3+B3:1.8 r:.3"; [br.play(tune(T), i * 3.5, 100) for i in (0, 4, 8, 12, 24, 28)]
    t = s.part(56, vol=-4, rev=.3, pan=-.1); t.play(tune("E5:1 F5:.5 E5:2 | B4:3.5 | C5:1 D5:.5 E5:2 | F5:1.5 E5:2 | E5:1 F5:.5 G5:2 | B5:3.5 | A5:1 G5:.5 D5:2 | F5:1.5 E5:2"), 28, 94); t.play(tune("A5:1.5 E5:2 | C5:1.5 E5:2 | G5:1.5 E5:2 | B4:3.5 | A4:1.5 C5:2 | F5:3.5 | G5:1.5 D5:2 | F5:1.5 E5:2"), 56, 96); st = s.part(48, vol=-6, rev=.3); pads(st, cs[16:24], 16, beats=3.5, centre=64, n=3, vel=78); return s
def glitch():
    s = Song("glitch", 140, 32, loud=-16); a = ["C#m", "C#m", "A", "B", "C#m", "E", "A", "G#7"]; cs = a * 2 + ["F#m", "A", "C#m", "E", "F#m", "A", "G#7sus", "G#7"] + a
    q = s.part(80, vol=-10, rev=.15, pan=-.35, lp=7000); arp(q, cs, [0, 1, 2, 3, 4, 3, 2, 1, 0, 2, 1, 3, 2, 4, 3, 5], .25, centre=66, vel=80, hold=.55, accent=[18, 0, 0, 6]); b = s.part(38, vol=0, rev=.03, lp=1800); bassline(b, cs, [(0, .4, "r"), (.75, .2, "r"), (1, .2, "o"), (1.75, .2, "r"), (2.5, .4, "r"), (3, .2, "o"), (3.5, .3, "f")], base=25, vel=106)
    k = s.kit(24, vol=1, rev=.08); s.grid(k, {36: "X.....x...x.....", 38: "....X..x.x..X..x", 42: "xoxxoxoxxoxxoxox"}, range(0, 32, 2)); s.grid(k, {36: "X.x.......x..x..", 38: "....X..x....Xxox", 46: "..x.......x....."}, range(1, 32, 2)); [k.play([(0, 1, 49)], i * 4, 96) for i in range(0, 32, 8)]
    l = s.part(81, vol=-9, rev=.25, pan=.15, lp=6500); l.play(tune("C#5:.5 E5:.25 C#5:.25 r:.5 G#5:.5 F#5:.5 E5:.5 r:1 | r:1 E5:.25 E5:.25 E5:.5 D#5:1 B4:1 | A4:.5 C#5:.5 E5:1 r:.5 F#5:.5 E5:1 | D#5:1.5 B4:2.5 | C#5:.5 E5:.25 C#5:.25 r:.5 G#5:.5 B5:.5 G#5:.5 r:1 | B5:1 G#5:.25 G#5:.25 G#5:.5 E5:2 | C#6:1 B5:.5 A5:.5 E5:2 | D#5:1 F#5:1 G#5:2"), 32, 92)
    l.play(tune("A5:1.5 F#5:.5 C#5:2 | E5:1 A5:1 C#6:2 | B5:1.5 G#5:.5 E5:2 | G#5:3 B5:1 | A5:1.5 F#5:.5 C#6:2 | E6:1 C#6:1 A5:2 | C#6:2 D#6:2 | C6:4"), 64, 88); c = s.part(8, vol=-6, rev=.3, pan=.4); arp(c, cs[24:], [4, -1, 3, 2, -1, 5, -1, 3], .5, 24, centre=78, vel=80, hold=1); pads(s.part(90, vol=-13, rev=.3), cs, centre=60, n=3, vel=70); return s
def weaver():
    s = Song("weaver", 132, 40, loud=-15.5); a = ["Dm", "Gm/Bb", "Bbmaj7/A", "A7"]; b2 = ["Dm", "Am", "G", "Bb", "Dm", "F", "Gm", "A7"]; cs = a * 4 + ["Ebmaj7", "Dm", "Ebmaj7", "Gm", "Bb", "Am", "Gm", "A7"] + b2 + a * 2
    st = s.part(48, vol=-1, rev=.25, pan=-.25); arp(st, cs, [0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0, 1, 2, 3], .25, centre=62, vel=80, hold=.7, accent=[24, 0, 0, 12, 0, 0]); d = s.part(43, vol=1, rev=.15); bassline(d, cs, [(0, .9, "r"), (1.5, .4, "r"), (2, .9, "r"), (3.5, .4, "a")], base=26, vel=98); h = s.part(46, vol=-7, rev=.4, pan=.4); arp(h, cs, [0, 2, 3, 4, 5, 4, 3, 2], .5, centre=64, vel=76, hold=2)
    ch = s.part(52, vol=-2, rev=.5); pads(ch, cs[:16], 0, centre=62, n=3, vel=74); ch.play(tune(LOOM), 64 + 0, 84, up=12) if False else None; pads(ch, cs[16:], 16, centre=65, n=4, vel=84); br = s.part(57, vol=1, rev=.3, pan=.15); br.play(tune(LOOM), 0, 96, up=-12); br.play(tune(LOOM), 32, 100, up=-12); hn = s.part(60, vol=0, rev=.4, pan=-.2); hn.play(tune(LOOM), 16, 94); hn.play(tune(LOOM), 48, 98); hn.play(tune("G4:2 Bb4:2 | A4:4 | Bb4:2 D5:2 | G4:4 | D5:2 F5:2 | E5:4 | D5:2 Bb4:2 | C#5:4"), 64, 98)
    t = s.part(56, vol=-1, rev=.35, pan=.05); t.play(tune(HOOK), 96, 104); br.play(tune("D3:1 Eb3:1 A3:2 | C3:1 D3:1 E3:2 | D3:1 G3:1 B3:2 | F3:2 Bb3:2 | D3:1 F3:1 A3:2 | A3:2 C4:2 | D3:1 G3:1 Bb3:2 | E3:2 C#3:2"), 96, 92); t.play(tune(LOOM), 128, 98, up=0); st2 = s.part(48, vol=-3, rev=.4, pan=.2); st2.play(tune(LOOM), 128, 96, up=12); st2.play(tune("A5:.5 G5:.5 D5:1.5 r:.5 F5:.5 E5:.5 | C6:2.5 Bb5:.5 A5:1 | G5:.5 A5:.5 Bb5:3 | A5:2 C#6:2"), 144, 100); hn.play(tune(LOOM), 144, 98)
    k = s.kit(16, vol=-3, rev=.15); s.grid(k, {36: "X.....x.x.....x.", 38: "....x.......x...", 42: "x.x.x.x.x.x.x.x."}, range(8, 40)); w = s.kit(48, vol=1, rev=.45); s.grid(w, {41: "X..x..x.x..x..x.", 36: "X.......x......."}, range(40)); [k.play([(0, 1.5, 49)], i * 4, 106) for i in (0, 8, 16, 24, 32)]; [fill(s, k, i) for i in (15, 23, 31, 39)]; s.grid(s.kit(0, vol=-13, rev=.3, pan=.45), {76: "x..x..x..x..x.x.", 77: "..x....x....x..."}, range(40)); return s
def loom():
    s = Song("loom", 112, 32, loud=-18); a = LOOM_CH + ["Dm", "Ebmaj7", "Gm", "A7"]; cs = a * 4; p = s.part(45, vol=0, rev=.25, pan=-.4); q = s.part(45, vol=-2, rev=.25, pan=.4); vs = voiced(cs, 62, 4)
    for i, v in enumerate(vs):   # two hands of the machine, one counting in threes and one in fours
        p.play([(k * .5, .3, v[k % 3]) for k in range(8)], i * 4, 78, accent=[18, 0, 0]); q.play([(k * .25, .2, v[(k * 3) % 4] + 12) for k in range(16) if (i * 16 + k) % 3 != 1], i * 4, 66)
    s.grid(s.kit(0, vol=-9, rev=.3), {76: "x..x..x..x..x..x", 77: ".o...o....o...o.", 75: "x.......o......."}, range(32)); s.grid(s.kit(48, vol=-1, rev=.5), {36: "X.......x.....x.", 41: "x.......o......."}, range(8, 32)); bassline(s.part(43, vol=1, rev=.2), cs, [(0, 1.9, "r"), (2, 1.9, "r")], base=26, vel=86); bassline(s.part(38, vol=-9, rev=.05, lp=700), cs, [(i * .5, .4, "r") for i in range(8)], base=26, vel=84)
    ch = s.part(52, vol=-5, rev=.6); pads(ch, cs[8:], 8, centre=62, n=3, vel=70); b = s.part(60, vol=-1, rev=.45, pan=.15); b.play(tune(LOOM), 32, 84); b.play(tune("F4:2 D4:2 | G4:3 Bb4:1 | A4:2 G4:2 | E4:4"), 48, 80); b.play(tune(LOOM), 96, 90); s.part(48, vol=-3, rev=.4, pan=-.15).play(tune(LOOM), 96, 84, up=12); s.part(56, vol=-7, rev=.55, pan=-.2).play(tune("r:8 A4:.5 G4:.5 D4:3 r:4 | r:8 A4:.5 G4:.5 D4:3 r:2 F4:1 E4:1"), 64, 74); return s
def club():
    s = Song("club", 92, 32, loud=-18, swing=.5); a = ["Cm9", "F13", "Bbmaj9", "Gm9", "Cm9", "F13", "Bbmaj9", "D7#5"]; b2 = ["Ebmaj9", "F13", "Dm7", "Gm9", "Cm9", "F13", "Bbmaj9", "D7#5"]; cs = a * 2 + b2 + a
    e = s.part(4, vol=1, rev=.2, pan=-.25); comp(e, cs, [(0, .9), (1.5, .8), (3.25, .6)], centre=62, vel=70); bassline(s.part(33, vol=2, rev=.05), cs, [(0, 1.1, "r"), (1.5, .4, "o"), (2, .7, "r"), (3, .4, "f"), (3.5, .4, "a")], base=31, vel=94); g = s.part(26, vol=-6, rev=.2, pan=.45); comp(g, cs, [(1, .2), (3, .2)], centre=67, n=3, vel=74)
    k = s.kit(8, vol=-1, rev=.12); s.grid(k, {36: "x......x..x.....", 38: "....x..g.g..x..g", 42: "x.xox.xox.xox.xo"}, [i for i in range(32) if i % 8 < 7]); s.grid(k, {36: "x......x", 38: "....x...", 42: "x.xox.xo"}, range(7, 32, 8)); [fill(s, k, i, i // 8 % 2) for i in range(7, 32, 8)]
    T = "r:.5 D5:.5 Eb5:.5 D5:.5 Bb4:1 G4:1 | r:.5 A4:.5 C5:.5 D5:1.5 C5:1 | D5:1.5 C5:.5 A4:1 F4:1 | G4:3 r:1 | r:.5 D5:.5 Eb5:.5 F5:.5 G5:1 Eb5:1 | r:.5 D5:.5 C5:.5 A4:1.5 G4:1 | F4:1.5 A4:.5 D5:2 | C5:1 Bb4:1 F#4:2"; x = s.part(66, vol=0, rev=.25, pan=.1, lp=6000); x.play(tune(T), 32, 86); x.play(tune("G5:1.5 F5:.5 D5:2 | Eb5:1.5 D5:.5 A4:2 | C5:1.5 D5:.5 F5:2 | D5:4 | Eb5:1 D5:.5 C5:.5 G4:2 | A4:1 C5:.5 D5:.5 Eb5:2 | D5:4 | r:4"), 64, 88); x.play(tune(T), 96, 90); t = s.part(56, vol=-5, rev=.3, pan=-.15); t.play(tune(T), 96, 78, up=0); s.part(16, vol=-13, rev=.2, pan=.3).play([(0, 4, 0)][:0]); pads(s.part(18, vol=-14, rev=.2, pan=.3), cs[16:], 16, centre=62, n=3, vel=74); return s
def dawn():   # after the fall, and under the credits
    s = Song("dawn", 100, 56, loud=-17); cs = SUN_CH + SUN_CH + ["Bbmaj7", "C6", "Am7", "Dm7", "Bbmaj7", "C6", "F", "F/A"] + SAM_CH[:0] + ["Bb", "C", "Dm", "F/A", "Gm9", "Bb", "C7sus", "C"] + SUN_CH * 3
    p = s.part(0, vol=0, rev=.3, pan=-.1); arp(p, cs[:8], [0, 2, 3, 2, 4, 3, 2, 1], .5, centre=58, vel=56, hold=2.2); p.play(tune(SUN), 0, 76, 1.05); comp(p, cs[8:], [(0, 1.4), (1.5, 1), (3, .9)], 8, centre=60, vel=64); g = s.part(25, vol=-3, rev=.2, pan=.4); arp(g, cs[8:], [0, 3, 1, 2, 4, 2, 3, 1, 0, 3, 1, 2, 5, 3, 2, 1], .25, 8, centre=57, vel=62, hold=2, accent=[16, 0, 0, 4])
    bassline(s.part(33, vol=0, rev=.05), cs[8:], [(0, 1.4, "r"), (1.5, .4, "r"), (2, .9, "f"), (3, .4, "r"), (3.5, .4, "a")], 8, base=29, vel=90); k = s.kit(8, vol=-3, rev=.15); s.grid(k, {36: "x.....x.x.......", 38: "....x.......x..g", 42: "x.o.x.o.x.o.x.o."}, [i for i in range(8, 56) if i % 8 < 7]); s.grid(k, {36: "x.....x.", 38: "....x...", 42: "x.o.x.o."}, range(15, 56, 8)); [fill(s, k, i, i // 8 % 2) for i in range(15, 56, 8)]; [k.play([(0, 1.5, 49)], i * 4, 92) for i in (8, 16, 24, 32, 40, 48)]
    st = s.part(48, vol=-3, rev=.4); pads(st, cs[8:], 8, centre=62, n=3, vel=68); st.play(tune(SUN), 128, 84, up=12); st.play(tune(SUN), 160, 88, up=12); f = s.part(73, vol=-4, rev=.35, pan=-.2); f.play(tune(SUN), 32, 74); c = s.part(42, vol=-1, rev=.35, pan=.15); c.play(tune("D4:2 F4:2 | E4:3 G4:1 | E4:2 C4:2 | F4:4 | D4:2 Bb3:2 | E4:2 G4:2 | F4:4 | A3:4"), 64, 78); hn = s.part(60, vol=-1, rev=.4, pan=.25); hn.play(tune("F4:4 | G4:4 | A4:4 | C5:4 | Bb4:4 | D5:4 | C5:4 | E5:4"), 96, 84); t = s.part(56, vol=-3, rev=.35, pan=-.05); t.play(tune(SUN), 160, 92); hn.play(tune("F4:4 | E4:4 | D4:4 | F4:4 | A4:4 | G4:4 | Bb4:4 | Bb4:2 C5:2"), 128, 80); hn.play(tune("F4:4 | E4:4 | D4:4 | F4:4 | A4:4 | G4:4 | Bb4:4 | Bb4:2 C5:2"), 160, 86); x = s.part(66, vol=-4, rev=.3, pan=.2, lp=5000); x.play(tune(SUN), 192, 80); return s
ALL = [title, day, night, fight, chase, inside, warm, dark, sad, gadfly, glitch, weaver, loom, club, dawn]
if __name__ == "__main__":
    for f in ALL:
        if len(sys.argv) < 3 or f.__name__ in sys.argv[2:]: save(f(), sys.argv[1])
