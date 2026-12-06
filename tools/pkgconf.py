"""Minimal pkg-config for cross-compiling against the Steam Runtime sysroot."""
import os, re, sys
ROOT = (os.environ.get('RB1_SYSROOT') or os.path.join(os.environ.get('RB1_TOOLS', os.path.dirname(os.path.abspath(__file__))), 'steamrt-sniper', 'sysroot')).replace(os.sep, '/')
DIRS = [ROOT + '/usr/lib/x86_64-linux-gnu/pkgconfig', ROOT + '/usr/share/pkgconfig']
SP = chr(92) + ' '  # Escaped, as pkg-config does.
cache = {}
def load(name):
    if name in cache: return cache[name]
    for d in DIRS:
        p = d + '/' + name + '.pc'
        if os.path.isfile(p):
            v, f = {'pc_sysrootdir': ROOT}, {}
            for line in open(p, encoding='utf-8'):
                line = line.split('#')[0].strip()
                m = re.match(r'([\w.]+)\s*=\s*(.*)', line)
                k = re.match(r'([\w.]+)\s*:\s*(.*)', line)
                x = lambda s: re.sub(r'\$\{([\w.]+)\}', lambda g: v.get(g[1], ''), s)
                if m and not (k and line.index(':') < line.index('=')): v[m[1]] = x(m[2])
                elif k: f[k[1]] = x(k[2])
            cache[name] = (v, f); return cache[name]
    return None
def reqs(s):
    t = re.sub(r'\s*(>=|<=|=|>|<|!=)\s*', r' \1 ', s.replace(',', ' ')).split(); out = []; i = 0
    while i < len(t):
        if i + 2 < len(t) and t[i + 1] in ('>=', '<=', '=', '>', '<', '!='): out.append((t[i], t[i + 1], t[i + 2])); i += 3
        else: out.append((t[i], None, None)); i += 1
    return out
def ver(s): return [int(x) for x in re.findall(r'\d+', s)]
def ok(r):
    p = load(r[0])
    if not p: return False
    if r[1] is None: return True
    a, b = ver(p[1].get('Version', '0')), ver(r[2]); n = max(len(a), len(b)); a += [0] * (n - len(a)); b += [0] * (n - len(b))
    return {'>=': a >= b, '<=': a <= b, '=': a == b, '>': a > b, '<': a < b, '!=': a != b}[r[1]]
def walk(names, keys, seen):
    for n in names:
        if n in seen or not load(n): continue
        seen.append(n)
        for k in keys: walk([r[0] for r in reqs(load(n)[1].get(k, ''))], keys, seen)
    return seen
def sysroot(s):
    return re.sub(r'(^|\s)-(I|L|isystem)\s*(/usr\S*|/lib\S*)', lambda m: '%s-%s%s%s' % (m[1], m[2], ROOT.replace(' ', SP), m[3]), s)
opts = [a for a in sys.argv[1:] if a.startswith('-')]
pk = reqs(' '.join(a for a in sys.argv[1:] if not a.startswith('-')))
if '--version' in opts: print('0.29.2'); sys.exit(0)
for r in pk:
    if not ok(r):
        if '--print-errors' in opts or '--errors-to-stdout' in opts: print('Package %s not found or wrong version' % r[0], file=sys.stderr)
        sys.exit(1)
var = [o.split('=', 1)[1] for o in opts if o.startswith('--variable=')]
out = []
if var: out = [load(r[0])[0].get(var[0], '') for r in pk]
elif '--modversion' in opts: out = [load(r[0])[1].get('Version', '') for r in pk]
else:
    names = [r[0] for r in pk]
    if '--cflags' in opts or '--cflags-only-I' in opts or '--cflags-only-other' in opts:
        fl = ' '.join(load(n)[1].get('Cflags', load(n)[1].get('CFlags', '')) for n in walk(names, ['Requires', 'Requires.private'], [])).split()
        fl = [x for x in fl if not ('--cflags-only-I' in opts and not x.startswith('-I')) and not ('--cflags-only-other' in opts and x.startswith('-I'))]
        out += list(dict.fromkeys(x for x in fl if x not in ('-I/usr/include',)))
    if any(o.startswith('--libs') for o in opts):
        fl = ' '.join(load(n)[1].get('Libs', '') for n in walk(names, ['Requires'], [])).split()
        if '--libs-only-l' in opts: fl = [x for x in fl if x.startswith('-l')]
        if '--libs-only-L' in opts: fl = [x for x in fl if x.startswith('-L')]
        if '--libs-only-other' in opts: fl = [x for x in fl if not x.startswith(('-l', '-L'))]
        out += list(dict.fromkeys(x for x in fl if x != '-L/usr/lib/x86_64-linux-gnu'))
    out = [sysroot(' '.join(out))] if out else []
print((' ' if not (var or '--modversion' in opts) else '\n').join(out))
