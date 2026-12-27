"""Translate the game's shaders for Metal. usage: metal.py DUMPDIR TOOLDIR [--check]
DUMPDIR holds what the game writes with TW_DUMP=DUMPDIR; TOOLDIR has glslang and spirv-cross.
Writes metal/shaders/*.metal and metal/table.h. Every shader is known by a hash of its original text, so the app
notices at once when the Metal copy is out of date. --check only compares, for the tests."""
import sys, os, re, glob, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
dump, tools = sys.argv[1], sys.argv[2]; check = '--check' in sys.argv
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'metal')
SIZE = {'float': (4, 4), 'int': (4, 4), 'vec2': (8, 8), 'vec3': (12, 16), 'vec4': (16, 16), 'mat4': (64, 16)}
CODE = {'float': 1, 'vec2': 2, 'vec3': 3, 'vec4': 4, 'int': 5, 'mat4': 16}
def fnv(t):
    h = 0xcbf29ce484222325
    for b in t.encode(): h = ((h ^ b) * 0x100000001b3) & (2**64 - 1)
    return h
def strip(t): return re.sub(r'//[^\n]*', '', t)
def names(s): return [(m.group(1), int(m.group(2) or 0)) for m in re.finditer(r'(\w+)(?:\[(\d+)\])?', s)]
DECL = r'(?<![\w(,])(flat )?%s ((?:highp |mediump )?)(\w+) ([\w\[\], ]+);'
class Shader: pass
def convert(src, vert, where):
    s = Shader(); s.hash = fnv(src); s.vert = vert; t = strip(src).replace('#version 300 es', '#version 310 es'); s.u = []; s.t = []
    def uni(m):
        kind = m.group(3)
        if kind.startswith('sampler'):
            out = ''
            for n, _ in names(m.group(4)): out += 'layout(binding=%d) uniform %s%s %s;' % (len(s.t), m.group(2), kind, n); s.t.append(n)
            return out
        s.u += [(n, kind, c) for n, c in names(m.group(4))]; return ''
    t = re.sub(DECL % 'uniform', uni, t)
    if vert: s.u.append(('uMetalY', 'float', 0)); t = t.replace('aM.xy+.5', 'aM.xy*255.+.5') # Metal does not turn plain bytes into floats
    at = 0; s.off = []
    for n, kind, c in s.u:
        size, align = SIZE[kind]
        if c: align = 16; size = (size + 15) // 16 * 16 * c
        at = (at + align - 1) // align * align; s.off.append(at); at += size
    s.size = (at + 15) // 16 * 16
    if s.u:
        block = 'layout(std140,binding=0) uniform U{%s};\n' % ''.join('%s %s%s;' % (k, n, '[%d]' % c if c else '') for n, k, c in s.u)
        head = t.index('sampler2DArray;') + len('sampler2DArray;'); t = t[:head] + '\n' + block + t[head:]
    def vary(m):
        return ''.join('layout(location=%d) %s%s %s%s %s;' % (where[n], m.group(1) or '', way, m.group(2), m.group(3), n) for n, _ in names(m.group(4)))
    way = 'out' if vert else 'in'; t = re.sub(DECL % way, vary, t)
    if not vert: t = re.sub(DECL % 'out', lambda m: 'layout(location=0) out %s %s;' % (m.group(3), m.group(4)), t)
    else:
        assert t.count('void main(){') == 1
        t = t.replace('void main(){', 'void main_(){') + '\nvoid main(){main_();gl_Position.y*=uMetalY;gl_Position.z=(gl_Position.z+gl_Position.w)*.5;}\n'
    s.glsl = t; s.name = ('v_' if vert else 'f_') + '%016x' % s.hash; return s
def msl(s, tmp):
    ext = 'vert' if s.vert else 'frag'; f = os.path.join(tmp, s.name + '.' + ext); open(f, 'w').write(s.glsl)
    def run(*a):
        r = subprocess.run(a, capture_output=True, text=True)
        if r.returncode: raise SystemExit('%s\n%s%s' % (s.name, r.stdout[-1500:], r.stderr[-1500:]))
    run(tools + '/glslang', '-G', f, '-o', f + '.spv')
    run(tools + '/spirv-cross', f + '.spv', '--msl', '--msl-version', '20100', '--msl-ios', '--msl-decoration-binding', '--rename-entry-point', 'main', s.name, ext, '--output', f + '.metal')
    t = open(f + '.metal').read()
    # The A8 takes comparison samplers only when they are written into the shader.
    for n in ('uFarT', 'uNearT'):
        k = n + 'Smplr'
        if k not in t: continue
        t = re.sub(r', (?:thread const |thread )?sampler&? ' + k + r'(?: \[\[sampler\(\d+\)\]\])?', '', t); t = re.sub(r', ' + k + r'\b', '', t)
        t = t.replace('using namespace metal;\n', 'using namespace metal;\nconstexpr sampler %s(coord::normalized, filter::linear, address::clamp_to_edge, compare_func::less_equal);\n' % k, 1)
    s.used = [(n, i) for i, n in enumerate(s.t) if re.search(r'\b%s \[\[texture\(%d\)\]\]' % (n, i), t)]
    s.block = '[[buffer(0)]]' in t; s.empty = not s.vert and 'return' not in t and 'out' not in t.split(s.name)[0]; s.msl = t; return s
progs = []; seen = {}
for k in sorted(int(os.path.basename(f)[:-5]) for f in glob.glob(dump + '/*.vert')):
    v, f = (open('%s/%d.%s' % (dump, k, e)).read() for e in ('vert', 'frag'))
    where = {}
    for m in re.finditer(DECL % 'out', strip(v)):
        for n, _ in names(m.group(4)): where.setdefault(n, len(where))
    # One vertex shader serves several fragment shaders, and always hands over the same list in the same order.
    for t, vert in ((v, True), (f, False)):
        if fnv(t) not in seen: seen[fnv(t)] = convert(t, vert, where)
        elif not vert: assert all(('location=%d) ' % where[n]) in seen[fnv(t)].glsl for n in where if re.search(r'\bin \w+ %s;' % n, seen[fnv(t)].glsl)), 'varyings differ'
if check:
    have = open(root + '/table.h').read(); gone = [s.name for s in seen.values() if s.name not in have]
    print('Metal shaders %s' % ('FAIL: out of date, run tools/metal.py (%d of %d)' % (len(gone), len(seen)) if gone else 'ok, all %d up to date' % len(seen))); sys.exit(bool(gone))
with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(4) as pool: all_ = list(pool.map(lambda s: msl(s, tmp), seen.values()))
for f in glob.glob(root + '/shaders/*.metal'): os.remove(f)
out = ['// Made by tools/metal.py. Do not edit.', '#pragma once', 'struct MUni { const char* name; int type, count, off; }; struct MTex { const char* name; int at; };', 'struct MFunc { unsigned long long hash; const char* name; int size; bool empty; std::vector<MUni> uni; std::vector<MTex> tex; };', 'static const std::vector<MFunc> MFUNCS = {']
for s in all_:
    open('%s/shaders/%s.metal' % (root, s.name), 'w').write(s.msl)
    out.append('    {0x%016xull, "%s", %d, %s, {%s}, {%s}},' % (s.hash, s.name, s.size if s.block else 0, 'true' if s.empty else 'false', ', '.join('{"%s", %d, %d, %d}' % (n, CODE[k], c, o) for (n, k, c), o in zip(s.u, s.off)) if s.block else '', ', '.join('{"%s", %d}' % x for x in s.used)))
open(root + '/table.h', 'w').write('\n'.join(out) + '\n};\n'); print(len(all_), 'shaders written')
