"""Shape our cast from MakeHuman's CC0 base mesh and fit each figure to the game's rig.
usage: human.py MAKEHUMAN_DATA_DIR OUT.bin [PREVIEW.png]
The base mesh and targets are CC0 (public domain). The recipes below, and so the faces, are our own."""
import sys, json, struct, numpy as np
D, OUT = sys.argv[1].rstrip('/') + '/', sys.argv[2]
V, F, G, cur = [], [], {}, None
for l in open(D + '3dobjs/base.obj'):
    if l.startswith('v '): V.append([float(x) for x in l.split()[1:4]])
    elif l.startswith('g '): cur = l.split()[1]
    elif l.startswith('f '):
        f = [int(x.split('/')[0]) - 1 for x in l.split()[1:]]; G.setdefault(cur, []).append(f)
BASE = np.array(V); NB = 13380; QUADS = np.array([f if len(f) == 4 else f + [f[2]] for f in G['body']]); LASH = np.array([f for s in 'lr' for f in G[f'helper-{s}-eyelashes-1']])
IDS = {k: sorted({i for f in g for i in f}) for k, g in G.items()}
def target(path, v, k):
    for l in open(D + 'targets/' + path + '.target'):
        if l[0] == '#' or not l.strip(): continue
        i, x, y, z = l.split(); v[int(i)] += np.array([float(x), float(y), float(z)]) * k
W = json.load(open(D + 'rigs/default_weights.mhw'))['weights']; SK = json.load(open(D + 'rigs/default.mhskel')); PAR = {b: d['parent'] for b, d in SK['bones'].items()}
def side(s): return 'L' if s > 0 else 'R'
def rot(a, b): # shortest turn from a to b
    a = a / np.linalg.norm(a); b = b / np.linalg.norm(b); v = np.cross(a, b); c = a @ b; K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return np.eye(3) + K + K @ K / (1 + c)
def about(ax, t): ax = ax / np.linalg.norm(ax); K = np.array([[0, -ax[2], ax[1]], [ax[2], 0, -ax[0]], [-ax[1], ax[0], 0]]); return np.eye(3) + np.sin(t) * K + (1 - np.cos(t)) * K @ K
def figure(r):
    v = BASE.copy(); g, age = r['sex'], r.get('age', {'young': 1})
    for race, a in r['mix'].items():
        for ag, k in age.items(): target(f'macrodetails/{race}-{g}-{ag}', v, a * k)
    for m, a in r['build'].items():
        for ag, k in age.items(): target(f'macrodetails/universal-{g}-{ag}-{m}', v, a * k)
    for t, k in r.get('shape', {}).items():
        for s in ('l', 'r') if '@' in t else ('',): target(t.replace('@', s), v, k)
    J = lambda n: v[IDS['joint-' + n]].mean(0); hd = lambda b: v[SK['joints'][SK['bones'][b]['head']]].mean(0)
    s0 = 1.775 / (v[:NB, 1].max() - v[:NB, 1].min()); y0 = v[:NB, 1].min(); s = s0
    hipY = (J('l-upper-leg')[1] - y0) * s; shY = (J('l-shoulder')[1] - y0) * s
    M = {} # bone: (3x3, offset)
    ky = (1.42 - .91) / (shY - hipY); A = np.diag([s * r.get('wide', 1), s * ky, s]); T = lambda p: A @ (p - np.array([0, J('l-upper-leg')[1], J('l-shoulder')[2]])) + np.array([0, .91, 0])
    tor = (A, T(np.zeros(3))); hk = r.get('head', 1) * s; nk = hd('head'); ec = (J('l-eye') + J('r-eye')) / 2; H = (np.eye(3) * hk, np.array([0, 1.6625, .0680]) - hk * ec); lift = H[1] + H[0] @ nk - T(nk) # the eyes sit where the game expects them; the neck follows
    for b in W: M[b] = tor
    def under(b, top):
        while b: 
            if b == top: return True
            b = PAR.get(b)
        return False
    for b in PAR:
        if under(b, 'head'): M[b] = H
    for b, k in (('neck01', .15), ('neck02', .45), ('neck03', .75)): M[b] = (A, tor[1] + lift * k)
    for q in (1, -1):
        n = side(q); l = n.lower(); hub = np.array([.185 * q, 1.42, 0]); sh, el, wr = J(l + '-shoulder'), J(l + '-elbow'), J(l + '-hand'); d = np.array([np.sin(1.0) * q, -np.cos(1.0), 0.]); move = hub - T(sh)
        for b, k in ((f'clavicle.{n}', .45), (f'shoulder01.{n}', .95)): M[b] = (A, tor[1] + move * k)
        def bone(R, len0, len1, a, at): # scale along the bone to fit the rig, evenly across it
            k = len1 / (len0 * s); S = s * (np.eye(3) + (k - 1) * np.outer(d, d)); m = S @ R; return (m, at - m @ a)
        R1 = rot(el - sh, d); up = bone(R1, np.linalg.norm(el - sh), .28, sh, hub); E = hub + d * .28; R2 = rot(R1 @ (wr - el), d) @ R1; P = hub + d * .53
        kn = [hd(f'finger{i}-1.{n}') for i in (2, 3, 4, 5)]; along = (kn[1] + kn[2]) / 2 - wr; along /= np.linalg.norm(along); lat = kn[0] - kn[3]; lat -= along * (lat @ along); lat /= np.linalg.norm(lat); B0 = np.stack([along, lat, np.cross(along, lat)], 1)
        fw = np.array([0, 0, 1.]); B1 = np.stack([d, fw, np.cross(d, fw)], 1); RH = B1 @ B0.T; tw = RH @ R2.T; ang = np.arctan2(np.array([tw[2, 1] - tw[1, 2], tw[0, 2] - tw[2, 0], tw[1, 0] - tw[0, 1]]) @ d / 2, (np.trace(tw) - 1) / 2)
        fl = np.linalg.norm(wr - el); g_ = r.get('hand', 1) * s
        M[f'upperarm01.{n}'] = up; M[f'upperarm02.{n}'] = up; M[f'lowerarm01.{n}'] = bone(about(d, ang * .25) @ R2, fl, .25, el, E); M[f'lowerarm02.{n}'] = bone(about(d, ang * .75) @ R2, fl, .25, el, E)
        h = (RH * g_, P - RH @ wr * g_)
        for b in PAR:
            if under(b, f'wrist.{n}'): M[b] = h
        for i in range(1, 6): # relaxed fingers
            Rf, off, ax = RH.copy(), h[1], fw * (-1 if q > 0 else 1)
            for j in (1, 2, 3):
                b = f'finger{i}-{j}.{n}'; a = hd(b); at = Rf @ a * g_ + off; t = (.22, .16, .18)[j - 1] if i == 1 else (.26 + .06 * i, .62 + .03 * i, .40)[j - 1]; Rf = about(ax, t) @ Rf
                if i == 1: Rf = about(np.cross(fw, d), (.46, .10, .16)[j - 1]) @ Rf # the thumb lies along the hand, not out from it
                elif j == 1: Rf = about(np.cross(fw, d), (3.5 - i) * .035) @ Rf # fingers side by side
                off = at - Rf @ a * g_; M[b] = (Rf * g_, off)
        hub = np.array([.095 * q, .91, 0]); hp, kn_, an = J(l + '-upper-leg'), J(l + '-knee'), J(l + '-ankle'); d = np.array([np.sin(.12) * q, -np.cos(.12), 0.]); R1 = rot(kn_ - hp, d); u = bone(R1, np.linalg.norm(kn_ - hp), .41, hp, hub); K = hub + d * .41; R2 = rot(an - kn_, d); lo = bone(R2, np.linalg.norm(an - kn_), .41, kn_, K); A2 = hub + d * .82
        for b in (f'upperleg01.{n}', f'upperleg02.{n}'): M[b] = u
        for b in (f'lowerleg01.{n}', f'lowerleg02.{n}'): M[b] = lo
        ft = J(l + '-foot-1') - an; fz = rot(np.array([ft[0], 0, ft[2]]), np.array([0, 0, 1.])); tilt = about(np.array([0, 0, 1.]), .12 * q); m = tilt @ fz * s
        for b in PAR:
            if under(b, f'foot.{n}'): M[b] = (m, A2 - m @ an)
    out = np.zeros_like(v); tot = np.zeros(len(v))
    for b, lst in W.items():
        if not lst: continue
        i = np.array([int(x[0]) for x in lst]); w = np.array([x[1] for x in lst]); m, o = M[b]; np.add.at(out, i, (v[i] @ m.T + o) * w[:, None]); np.add.at(tot, i, w)
    ok = tot > 1e-6; out[ok] /= tot[ok][:, None]; out[~ok] = v[~ok] @ H[0].T + H[1]
    eyes = []
    for l in 'lr':
        e = out[IDS[f'helper-{l}-eye']]; c = (e.max(0) + e.min(0)) / 2; eyes.append([*c, (e.max(0) - e.min(0))[:2].mean() / 2])
    up, lo_ = out[IDS['helper-upper-teeth']], out[IDS['helper-lower-teeth']]; mouth = np.array([0, (up[:, 1].min() + lo_[:, 1].max()) / 2, max(up[:, 2].max(), lo_[:, 2].max())])
    if r.get('head_only'): # Junie is a child: only her head and hands are kept
        far = np.abs(out[:, 0]) ; ok2 = ((out[:, 1] > 1.44) & (far < .13)) | (((far - .185) * np.sin(1.0) + (1.42 - out[:, 1]) * np.cos(1.0)) > .46); out[~ok2] = 0
    return out, eyes, mouth
CAU, AFR, ASI = 'caucasian', 'african', 'asian'; A, MX, MN = 'averagemuscle', 'maxmuscle', 'minmuscle'; aw, mw, nw = '-averageweight', '-maxweight', '-minweight'
CAST = [ # in the order of BodyKind; every face is its own mixture
 ('hero',  dict(sex='male', mix={CAU: .6, AFR: .2, ASI: .2}, build={MX + aw: .75, A + nw: .25}, wide=1.03)),
 ('alex',  dict(sex='male', mix={CAU: .62, AFR: .16, ASI: .22}, build={A + aw: .55, A + nw: .45}, shape={'nose/nose-width1-incr': .2, 'chin/chin-width-incr': .25, 'head/head-oval': .35, 'eyes/@-eye-scale-incr': .15, 'cheek/@-cheek-volume-decr': .15})),
 ('priya', dict(sex='female', mix={ASI: .35, CAU: .40, AFR: .25}, build={A + aw: .6, A + nw: .4}, head=.98, shape={'eyes/@-eye-scale-incr': .30, 'head/head-oval': .4})),
 ('dez',   dict(sex='male', mix={AFR: .85, CAU: .15}, build={A + aw: .65, A + mw: .35}, shape={'head/head-round': .35})),
 ('sam',   dict(sex='male', age={'young': .45, 'old': .55}, mix={AFR: .70, CAU: .30}, build={A + mw: .55, A + aw: .45}, shape={'head/head-rectangular': .3})),
 ('junie', dict(sex='female', age={'child': .75, 'young': .25}, mix={CAU: .75, ASI: .25}, build={A + aw: 1.}, head_only=True)),
 ('voss',  dict(sex='male', age={'young': .55, 'old': .45}, mix={CAU: 1.}, build={A + aw: .7, A + nw: .3}, shape={'head/head-rectangular': .35, 'cheek/@-cheek-volume-decr': .35})),
 ('gadfly', dict(sex='male', mix={CAU: .5, ASI: .5}, build={MX + nw: .5, MX + aw: .5}, wide=1.03)),
 ('glitch', dict(sex='male', mix={ASI: .55, CAU: .45}, build={A + nw: .7, A + aw: .3}, shape={'head/head-triangular': 0, 'head/head-diamond': .4})),
 ('man',   dict(sex='male', age={'young': .7, 'old': .3}, mix={CAU: .45, AFR: .30, ASI: .25}, build={A + aw: .8, A + mw: .2})),
 ('woman', dict(sex='female', age={'young': .75, 'old': .25}, mix={CAU: .40, AFR: .35, ASI: .25}, build={A + aw: 1.}, head=.98)),
]
for n_, r in CAST: # everyone is dressed: a smooth chest, so cloth hangs cleanly
    if n_ != 'junie': r.setdefault('shape', {}).update({'breast/nipple-point-decr': 1, 'breast/nipple-size-decr': 1})
for _, r in CAST:
    if 'shape' in r: r['shape'] = {k: x for k, x in r['shape'].items() if x}
if __name__ == '__main__':
    figs = [(n, *figure(r)) for n, r in CAST]; keep = np.concatenate([np.arange(NB), np.unique(LASH)]); new = -np.ones(len(BASE), int); new[keep] = np.arange(len(keep)); q = new[QUADS]; la = new[LASH]
    with open(OUT, 'wb') as f:
        f.write(struct.pack('<5I', 0x324e4d48, len(figs), len(keep), len(q), len(la))); f.write(q.astype('<u2').tobytes()); f.write(la.astype('<u2').tobytes())
        for n, v, e, mo in figs: f.write(np.array(e, '<f4').tobytes()); f.write(mo.astype('<f4').tobytes()); f.write(np.round(v[keep] * 17000).clip(-32767, 32767).astype('<i2').tobytes())
    for n, v, e, mo in figs: b = v[:NB]; print(f"{n:7s} mouth {mo.round(4)} x {b[:,0].min():.3f}..{b[:,0].max():.3f} y {b[:,1].min():.3f}..{b[:,1].max():.3f} z {b[:,2].min():.3f}..{b[:,2].max():.3f} eye {np.round(e[0],4)}")
    if len(sys.argv) > 3: # quick shaded look, front and a face
        from PIL import Image
        tiles = []
        for n, v, e, mo in figs:
            if n == 'junie': continue
            t = np.concatenate([QUADS[:, [0, 1, 2]], QUADS[:, [0, 2, 3]]]); p = v[t]; N = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]); N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12
            for (yaw, cx, cy, half) in ((.45, 0, .92, .95), (.45, 0, 1.63, .17)):
                S = 330; c, s_ = np.cos(yaw), np.sin(yaw); X = p[:, :, 0] * c - p[:, :, 2] * s_; Z = p[:, :, 0] * s_ + p[:, :, 2] * c; Y = p[:, :, 1]; Lx = N[:, 0] * c - N[:, 2] * s_; Lz = N[:, 0] * s_ + N[:, 2] * c; sh = np.clip(.25 + .75 * (Lx * .45 + N[:, 1] * .45 + Lz * .77), .05, 1); im = np.full((S, S), 40, 'u1'); zb = np.full((S, S), -9.)
                u = (X - cx) / half * S / 2 + S / 2; w = S / 2 - (Y - cy) / half * S / 2
                for i in np.nonzero(Lz > 0)[0]:
                    x0, x1, y0, y1 = int(max(u[i].min(), 0)), int(min(u[i].max() + 1, S - 1)), int(max(w[i].min(), 0)), int(min(w[i].max() + 1, S - 1))
                    if x0 >= x1 or y0 >= y1: continue
                    gx, gy = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1)); a, b, c_ = [(u[i][k], w[i][k]) for k in range(3)]; de = (b[1] - c_[1]) * (a[0] - c_[0]) + (c_[0] - b[0]) * (a[1] - c_[1])
                    if abs(de) < 1e-9: continue
                    l0 = ((b[1] - c_[1]) * (gx - c_[0]) + (c_[0] - b[0]) * (gy - c_[1])) / de; l1 = ((c_[1] - a[1]) * (gx - c_[0]) + (a[0] - c_[0]) * (gy - c_[1])) / de; l2 = 1 - l0 - l1; z = l0 * Z[i][0] + l1 * Z[i][1] + l2 * Z[i][2]; m = (l0 >= -.01) & (l1 >= -.01) & (l2 >= -.01) & (z > zb[y0:y1 + 1, x0:x1 + 1]); zb[y0:y1 + 1, x0:x1 + 1][m] = z[m]; im[y0:y1 + 1, x0:x1 + 1][m] = int(sh[i] * 230)
                tiles.append(im)
        cols = 6; rows = -(-len(tiles) // cols); sheet = np.full((rows * 330, cols * 330), 40, 'u1')
        for k, im in enumerate(tiles): sheet[(k // cols) * 330:(k // cols + 1) * 330, (k % cols) * 330:(k % cols + 1) * 330] = im
        Image.fromarray(sheet).save(sys.argv[3])
