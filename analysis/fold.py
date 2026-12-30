"""fold.py N[,N..]|N-M : code segment 2 as folded expressions, one statement a line (never the licence check).

Follows registers and the stack through each basic block.  Far words are paired, call arguments collected."""
import re, sys, struct
import common
from common import HERE, NE
LIC = 20
PATH = 'ref/NFOTM.DLL'
ne = NE(HERE / PATH); DATA = bytearray(ne.segs[2]['data']); DATA[0:4] = b'\xff' * 4
ARGC = dict(sprintf=-4, spr=-2, numopt=3, ynopt=1, register_textvar=4, tlcpmt=0, uacoff=1, l2as=2, rtkick=3, hasmkey=1, setbtv=2, rstbtv=0, stgopt=1, stpbtvl=4, ptrtile=3, tokopt=-9, ulto=1, ulto_a=1, ultoa=5, obtbtvl=7, uhskey=4, opnbtv=3, fnd1st=5, delbtv=0, insbtv=2, clsbtv=2, updbtv=2, strupr=2, odedcrd=5, qrybtv=4, gdedcrd=6, addhook=4, otstcrd=4, gmdnam=2, stzcpy=5, register_module=2, opnmsg=2, alczer=1, time=2, srand=1, fsdroom=4, dclvda=1, fopen=4, fclose=2, mkdir=2, fread=6, setmem=4, strcpy=4, fwrite=6, setmbk=2, haskey=2, prfmlt=-1, pmlt=-2, prfmsg=-1, outmlt=1, rstrxf=0, rstmbk=0, btuoes=2, btuhcr=2, btuscr=2, btuxnf=3, btuchi=3, sameas=4, fseek=5, atol=2, parsin=0, rstrin=0, strncpy=5, ftgnew=0, ftgsbm=2, clrmlt=0, outprf=1, clrprf=0, btumil=2, rand=0, toupper=1, strlen=2, sameto=4, memcpy=5, now=0, nctime=1, strcat=4, shocst=-4, btuinj=2, unlink=2, fsdapr=5, fsdrft=0, fsdbkg=2, fsdego=4, fsdfxt=4, free=2, clsmsg=2, btuxmn=3, dfsthn=0, fprintf=-4, today=0, ncdate=1, curusr=1, injoth=0, getlst=4, fndkey=5, stzcat=5)
MSGTXT = {}


def fmtwords(t):
    n = 0
    for l, c in re.findall(r'%[-0-9.]*(l?)([a-zA-Z%])', t):
        if c != '%': n += 2 if l or c == 's' else 1
    return n
MSG = {}
for l in (HERE / 'obj/NFOTM.H').read_text('latin1').splitlines():
    m = re.match(r'#define (\w+)\s+(\d+)', l)
    if m: MSG[int(m[2])] = m[1]
MSGF = {'prfmsg', 'prfmlt', 'pmlt'}
_t = (HERE / 'ref/NFOTM.MSG').read_text('latin1')
for _n, _x in re.findall(r'(?m)^(\w+) \{((?:[^}~]|~.)*)\}', _t): MSGTXT[_n] = _x
RELS = {(r['seg'], r['off']): r['target'] for r in ne.rels}
NAMES = {}
nf = HERE / 'analysis/names.txt'
if nf.exists():
    for l in nf.read_text().splitlines():
        w = l.split()
        if len(w) >= 2: NAMES[int(w[0], 16)] = (w[1], int(w[2]) if len(w) > 2 else 2)
FN = {}
ff = HERE / 'analysis/fnames.txt'
if ff.exists():
    for l in ff.read_text().splitlines():
        w = l.split()
        if len(w) >= 2: FN[int(w[0])] = w[1]


def dname(off):
    if off in NAMES: return NAMES[off][0]
    b = [k for k in NAMES if k <= off < k + NAMES[k][1]]
    if b:
        k = max(b); return f'{NAMES[k][0]}+{off - k:#x}'
    return f'D_{off:x}'


def cstr(off):
    if off >= len(DATA): return None
    e = DATA.find(b'\0', off)
    s = DATA[off:e]
    if all(32 <= c < 127 or c in (27, 13, 10, 7, 8, 9) for c in s) and off >= 0x1a46 and off != 0x1cb3:
        return '"' + s.decode('latin1').replace('\\', '\\\\').replace('\x1b', '\\e').replace('\r', '\\r').replace('\n', '\\n').replace('"', '\\"').replace('\7','\\a').replace('\b','\\b') + f'"@{off:x}'
    return None


class V:
    """word value: kind, ...   ('i',n) ('s',text) ('m',seg,base,off) ('lo',text) ('hi',text) ('sum',V,text) ('ds',) ('ss',) ('lea',off)"""

def fmt(v):
    k = v[0]
    if k == 'i': return str(v[1] - 65536 if v[1] > 0xfff0 else v[1])
    if k == 's': return v[1]
    if k == 'm': return mem(v)
    if k in ('lo', 'hi'): return v[1] if k == 'lo' else f'HI({v[1]})'
    if k == 'sum': return f'({fmt(v[1])}+{v[2]})'
    if k == 'dsa': return f'({v[2]}+{v[1]})'
    if k == 'lea': return '&' + loc(v[1])
    return k.upper()

def loc(o): return f'v{-o:x}' if o < 0 else f'a{(o - 6) // 2}'

def mem(v, p=''):
    _, seg, base, off = v
    if seg == 'ss': s = loc(off) + (f'[{base}]' if base else '')
    elif seg == 'ds': s = dname(off) + (f'[{base}]' if base else '')
    elif seg == 'imp': s = base + (f'+{off}' if off else '')
    elif seg == 'far': s = f'{base}->{off:x}'
    else: s = f'{seg}:[{base}+{off:x}]'
    return p + s

def pair(lo, hi):
    if lo[0] == 'impoff' and hi == ('impseg', lo[1]): return lo[1].lstrip('_').lower()
    if lo[0] == 'm' and hi[0] == 'm' and lo[1:3] == hi[1:3] and hi[3] == lo[3] + 2: return mem(lo, '' if lo[1] == 'imp' else 'L:')
    if lo[0] == 'lo' and hi[0] == 'hi' and lo[1] == hi[1]: return lo[1]
    if hi[0] == 'ds':
        if lo[0] == 'i': return cstr(lo[1]) or '&' + dname(lo[1])
        if lo[0] == 'sum': return None
        if lo[0] == 'dsa': return f'&{dname(lo[1])}[{lo[2]}]'
    if hi[0] == 'ss' and lo[0] == 'lea': return '&' + loc(lo[1])
    if hi[0] == 'ss' and lo[0] == 'ssa': return f'&{loc(lo[1])}[{lo[2]}]'
    if lo[0] == 'sum':
        q = pair(lo[1], hi)
        if q: return f'({q}+{lo[2]})'
    if lo[0] == 'i' and hi[0] == 'i': return f'{lo[1] | hi[1] << 16}L'
    if hi == ('i', 0): return f'(ulong){fmt(lo)}'
    return None

REG16 = ('ax', 'bx', 'cx', 'dx', 'si', 'di')
R8 = {'al': 'ax', 'ah': 'ax', 'bl': 'bx', 'bh': 'bx', 'cl': 'cx', 'ch': 'cx', 'dl': 'dx', 'dh': 'dx'}


def usedef(t):
    """registers read, registers written"""
    op, _, a = t.partition(' ')
    regs = lambda s: {R8.get(x, x) for x in re.findall(r'\b(ax|bx|cx|dx|si|di|es|al|ah|bl|bh|cl|ch|dl|dh)\b', s)}
    ops = a.split(',')
    if op.startswith('call'): return set(), {'ax', 'bx', 'cx', 'dx', 'es'}
    if op.startswith('j'): return regs(a), set()
    if op in ('push', 'cmp', 'test'): return regs(a), set()
    if op == 'pop': return set(), regs(a)
    if op == 'cwd': return {'ax'}, {'dx'}
    if op == 'cbw': return {'ax'}, {'ax'}
    if op in ('xor', 'sub') and len(ops) == 2 and ops[0] == ops[1]: return set(), regs(a)
    if op in ('idiv', 'div', 'mul') or op == 'imul' and len(ops) == 1: return regs(a) | {'ax', 'dx'}, {'ax', 'dx'}
    if op in ('les', 'lds'): return regs(ops[1]), regs(ops[0]) | {'es'}
    if op in ('mov', 'lea', 'movzx') or op == 'imul' and len(ops) == 3:
        d = ops[0]; isr = '[' not in d and ':' not in d
        return regs(','.join(ops[1:])) | (set() if isr and d not in R8 else regs(d)), regs(d) if isr else set()
    if op.startswith('rep') or op in ('movs', 'stos'): return {'ax', 'cx', 'si', 'di', 'es'}, {'cx', 'si', 'di'}
    d = ops[0]; isr = '[' not in d and ':' not in d
    return regs(a), regs(d) if isr else set()


def tidy(res):
    """the per-user pointer table, indexed through si or di, as ME"""
    out = []; i = 0
    while i < len(res):
        m = re.match(r'  (si|di) = (.*)$', res[i])
        if m and i + 2 < len(res) and res[i + 1] == f'  {m[1]} <<= 2' and re.match(rf'  {m[1]} = (L:)?port\[{m[1]}\]$', res[i + 2]):
            r = m[1]; k = 'ME' if m[2] == 'P' else f'PORT[{m[2]}]'; j = i + 3; i = j
            while j < len(res) and not re.match(rf'  {r} = |  {r} <<=', res[j]):
                res[j] = res[j].replace(f'old{{port+0x2[{r}]}}::{r}->', k + '->').replace(f'HI(L:port[{r}])::{r}->', k + '->') \
                    .replace(f'old{{port+0x2[{r}]}}::{r}', k).replace(f'HI(L:port[{r}])::{r}', k)
                j += 1
            continue
        out.append(res[i]); i += 1
    t = '\n'.join(out)
    t = t.replace('L:port[(P<<2)]', 'ME').replace('port[(P<<2)]', 'ME').replace('L:margv+', 'margv+')
    t = re.sub(r'L:port\[\((\w+)<<2\)\]', r'PORT[\1]', t); t = re.sub(r'\bport\[\((\w+)<<2\)\]', r'PORT[\1]', t)
    t = re.sub(r'\(ME\+(\d+)\)', lambda m: f'&ME->{int(m[1]):x}', t)
    t = re.sub(r', port\+0x2\[\(P<<2\)\]', '', t)
    return t.split('\n')


class Fold:
    def __init__(s, rows, starts, idx):
        s.rows = rows; s.starts = starts; s.idx = idx; s.out = []; s.R = {}; s.st = []; s.n = 0; s.flag = None; s.states = {}
        s.targets = {}
        for r in rows:
            m = re.match(r'j\w+ 0x([0-9a-f]+)$', r[2])
            if m: s.targets.setdefault(int(m[1], 16), []).append(r[0])
            m = re.match(r'(?:dw|case \d+:) 0x([0-9a-f]+)$', r[2])
            if m: s.targets.setdefault(int(m[1], 16), []).append(0)
        s.live()

    def live(s):
        rows = s.rows; ix = {r[0]: i for i, r in enumerate(rows)}; L = [set() for _ in rows] + [set()]
        for _ in range(6):
            for i in range(len(rows) - 1, -1, -1):
                t = rows[i][2]; u, d = usedef(t)
                o = set(L[i + 1]) if t not in ('retf',) and not t.startswith('jmp') else set()
                if t == 'retf': o = {'ax', 'dx'}
                m = re.match(r'j\w+ 0x([0-9a-f]+)$', t)
                if m and int(m[1], 16) in ix: o |= L[ix[int(m[1], 16)]]
                L[i] = (o - d) | u
        s.L = {r[0]: L[i] for i, r in enumerate(rows)}

    def emit(s, a, t): s.out.append((a, t))

    def reg(s, r):
        if r in ('si', 'di'): return ('s', r)
        if r in R8:
            v = s.R.get(R8[r], ('s', R8[r] + '?'))
            if v[0] == 'i': return ('i', v[1] & 255 if r[1] == 'l' else v[1] >> 8)
            if r[1] == 'l': return v if v[0] == 'b' or v[0] == 's' and v[1].startswith('B:') else ('s', f'{fmt(v)}.b')
            return ('s', f'{fmt(v)}.hb')
        if r == 'ds': return ('ds',)
        if r == 'ss': return ('ss',)
        if r == 'cs': return ('cs',)
        return s.R.get(r, ('s', r + '?'))

    def operand(s, t, note, size=2):
        t = t.strip()
        if t in REG16 or t in R8 or t in ('es', 'ds', 'ss', 'cs'): return s.reg(t)
        m = re.match(r'(-?)(?:0x)?([0-9a-f]+)$', t)
        if m and (t[-2:-1] or t == '1'):
            if note and not note.endswith(' seg') and note.startswith('_') and s.op == 'push': return ('impoff', note)
            if note == 'seg S3': return ('ds',)
            if note.endswith(' seg'): return ('impseg', note[:-4])
            n = int(m[2], 16)
            return ('i', (-n if m[1] else n) & 0xffff)
        if 'BYTE' in t: size = 1
        m = re.match(r'(?:(?:WORD|BYTE|DWORD) PTR )?(?:(\w\w):)?(.*)$', t)
        seg, e = m[1], m[2]
        v = s.address(seg, e, note)
        return ('s', 'B:' + mem(v)) if size == 1 else v

    def address(s, seg, e, note):
        e = e.strip('[]'); off = 0; parts = []
        for sg, x in re.findall(r'([+-]?)([^+-]+)', e):
            if x.startswith('0x'): off += int(x, 16) * (-1 if sg == '-' else 1)
            else: parts.append(x)
        if parts and parts[0] == 'bp':
            idx = '+'.join(fmt(s.reg(p)) for p in parts[1:]); return ('m', 'ss', idx, off)
        if seg == 'es':
            es = s.R.get('es', ('s', 'es?'))
            if note and es[0] == 'impseg': return ('m', 'imp', note.lstrip('_').lower(), off)
            if es[0] == 'ds': seg = 'ds'
            elif es[0] == 'ss': seg = 'ss'
            else:
                for i, p in enumerate(parts):
                    q = pair(s.reg(p), es)
                    if q:
                        rest = [fmt(s.reg(x)) for j, x in enumerate(parts) if j != i]
                        return ('m', 'far', q + ''.join(f'+{x}' for x in rest), off & 0xffff)
                return ('m', 'far', f'{fmt(es)}::' + '+'.join(fmt(s.reg(p)) for p in parts), off & 0xffff)
        if seg == 'cs': return ('m', 'cs', '+'.join(fmt(s.reg(p)) for p in parts), off & 0xffff)
        idx = []
        for p in parts:
            v = s.reg(p)
            if v[0] == 'dsa': off += v[1]; idx.append(v[2])
            elif v[0] == 'lea' and seg == 'ss': off += v[1]
            elif v[0] == 'ssa' and seg == 'ss': off += v[1]; idx.append(v[2])
            else: idx.append(fmt(v))
        return ('m', seg or 'ds', '+'.join(idx), off & 0xffff if seg != 'ss' else off)

    def kill(s, text):
        """text changed: values that mention it are old ones"""
        t = text.removeprefix('L:').removeprefix('B:')
        def fix(v):
            if v[0] in ('i', 'ds', 'ss', 'impseg', 'lea', 'impoff'): return v
            f = fmt(v)
            if re.search(r'(?<![\w+>])' + re.escape(t) + r'(?![\w])', f) and 'old{' not in f:
                if v[0] in ('lo', 'hi'): return (v[0], 'old{' + v[1] + '}')
                return ('s', 'old{' + f + '}')
            return v
        s.R = {k: fix(v) for k, v in s.R.items()}; s.st = [fix(v) for v in s.st]

    def setreg(s, a, r, v):
        if r in ('si', 'di'):
            if fmt(v) != r: s.emit(a, f'{r} = {fmt(v)}'); s.kill(r)
        elif r in R8:
            if r[1] == 'l': s.R[R8[r]] = v if v[0] == 'i' else ('s', fmt(v))
            elif v == ('i', 0): pass
            else: s.R[R8[r]] = ('s', f'[{fmt(s.reg(R8[r]))}].h={fmt(v)}')
        else: s.R[r] = v

    def merge(s, a, back):
        inc = s.states.get(a, [])
        if s.dead is False: inc = inc + [(dict(s.R), list(s.st))]
        lv = s.L.get(a, set())
        if not inc: s.R = {}; s.st = []; return
        R = {}
        for r in ('ax', 'bx', 'cx', 'dx', 'es'):
            vs = []
            for st in inc:
                v = st[0].get(r)
                if v not in vs: vs.append(v)
            if back and r in lv:
                s.emit(a, f'  loop {r}: ' + ' | '.join(fmt(v) if v else '?' for v in vs)); continue
            if back: continue
            if len(vs) == 1:
                if vs[0]: R[r] = vs[0]
            elif r in lv: R[r] = ('s', '(' + ' | '.join(fmt(v) if v else '?' for v in vs) + ')')
        if 'dx' in lv and 'ax' in lv and not back:
            ps = []
            for st in inc:
                l, h = st[0].get('ax'), st[0].get('dx')
                ps.append(pair(l, h) if l and h else None)
            if all(ps):
                t = '(' + ' | '.join(dict.fromkeys(ps)) + ')' if len(set(ps)) > 1 else ps[0]
                R['ax'] = ('lo', t); R['dx'] = ('hi', t)
        ln = min(len(x[1]) for x in inc); st = []; i = 0
        while i < ln:
            vs = list(dict.fromkeys(x[1][i] for x in inc))
            if len(vs) == 1: st.append(vs[0]); i += 1; continue
            st.append(('s', '(' + ' | '.join(fmt(v) for v in vs) + ')')); i += 1
        # pointers that differ only in the low word keep their text
        for i in range(ln):
            if i and st[i - 1] == ('ds',) and all(x[1][i][0] == 'i' for x in inc) and st[i][0] == 's':
                t = '(' + ' | '.join(pair(x[1][i], ('ds',)) for x in inc) + ')'
                st[i - 1] = ('hi', t); st[i] = ('lo', t)
        s.R = R; s.st = st

    def fall(s, a):
        if s.dead is False and s.st: s.out.insert(-1, (a, '    ~fall stack: ' + ', '.join(MSG.get(v[1], '?') + f'={v[1]}' if v[0] == 'i' and len(s.st) == 1 else fmt(v) for v in s.st[::-1])))

    def args(s, n):
        w = s.st[len(s.st) - n:] if n else []
        if n: s.st = s.st[:-n]
        w = w[::-1]; out = []; i = 0
        while i < len(w):
            if i + 1 < len(w):
                p = None if w[i][0] == 'i' and w[i + 1][0] == 'i' or w[i][0] not in ('i','sum','lo','m','dsa','lea','ssa','impoff') or (w[i+1]==('i',0) and w[i][0]!='sum') else pair(w[i], w[i + 1])
                if p: out.append(p); i += 2; continue
            out.append(fmt(w[i])); i += 1
        return out

    def run(s):
        rows = s.rows; i = 0; s.dead = False; N = len(rows)
        while i < N:
            a, n, t, note = rows[i]
            if a in s.targets:
                back = any(f > a for f in s.targets[a]); s.emit(a, 'LABEL'); s.fall(a); s.merge(a, back); s.dead = False; s.last = None
            i = s.step(i)
        return s.finish()

    def step(s, i):
        rows = s.rows; a, n, t, note = rows[i]; op, _, rest = t.partition(' ')
        if op == 'dw': s.emit(a, t); return i + 1
        ops = [x for x in rest.split(',')] if rest else []
        nxt = rows[i + 1][2] if i + 1 < len(rows) else ''
        last = getattr(s, 'last', None); s.last = None; s.op = op
        if op in ('nop', 'leave', 'cld') or t == 'push cs' or t == 'push bp' or t == 'mov bp,sp' or t == 'pop ds' or t == 'pop bp': return i + 1
        if op == 'enter': return i + 1
        if op == 'xchg': s.R[ops[0]], s.R[ops[1]] = s.reg(ops[1]), s.reg(ops[0]); return i + 1
        if op == 'case': s.emit(a, t); return i + 1
        if t in ('push ds', 'push si', 'push di') and i < 6 and not s.R: return i + 1
        if t in ('pop si', 'pop di'): return i + 1
        if op == 'retf':
            v = s.reg('ax') if 'ax' in s.R else None; d = s.R.get('dx')
            p = pair(v, d) if v and d else None
            s.emit(a, f'return {p if p else fmt(v) if v else ""}'); s.dead = True; return i + 1
        if op == 'push':
            s.st.append(s.operand(rest, note)); return i + 1
        if op == 'pop': s.R[rest] = s.st.pop() if s.st else ('s', rest + '?'); return i + 1
        if op == 'call':
            if note.startswith('F_'): return s.helper(i, note)
            if note: f = note.lstrip('_').lower()
            else:
                m = re.match(r'call 0x([0-9a-f]+)$', t); j = s.starts.get(int(m[1], 16)) if m else None
                f = FN.get(j, f'f{j}') if j is not None else t
            if note.startswith('S'): f = note
            j = i + 1; n = ARGC.get(f)
            if n is None and not note.startswith('F_') and note.startswith('_') is False and f in ANAMES: n = ANAMES[f]
            if n is None: n = 0; s.emit(a, '?? argc ' + f)
            if n < 0:
                k = -n; top = s.st[::-1]; txt = None
                if f in ('prfmlt', 'prfmsg'):
                    if len(top) >= k and top[k - 1][0] == 'i': txt = MSGTXT.get(MSG.get(top[k - 1][1]), '')
                elif len(top) >= k:
                    q = top[k - 2]; q = re.search(r'"(.*)"@', pair(q, top[k - 1]) or fmt(q)); txt = q[1] if q else None
                n = k + fmtwords(txt) if txt is not None else 0
                if txt is None: s.emit(a, '?? format')
            if re.match(r'add sp,0x', nxt): j += 1
            else:
                while j < len(rows) and rows[j][2] == 'pop cx': j += 1
            ar = s.args(min(n, len(s.st)))
            if f in MSGF and ar and ar[0].isdigit(): ar[0] = MSG.get(int(ar[0]), ar[0])
            if f == 'gabbtv' and len(ar) > 1: pass
            s.n += 1; nm = f'r{s.n}'
            s.emit(a, f'{nm} = {f}({", ".join(ar)})')
            s.R = {'ax': ('lo', nm), 'dx': ('hi', nm)}; return j
        if op.startswith('j'): return s.jump(i)
        if op == 'cmp' or op == 'test' or (op == 'or' and ops[0] == ops[1]) or (op == 'and' and ops[0] == ops[1]):
            x, y = s.operand(ops[0], note), s.operand(ops[1], note)
            s.flag = ('cmp', x, ('i', 0) if op in ('or', 'and') else y, 'test' if op == 'test' else '', 'or' if op == 'or' else ''); return i + 1
        if op == 'cwd': s.R['dx'] = ('hi', f'(long){fmt(s.reg("ax"))}'); s.R['ax'] = ('lo', f'(long){fmt(s.reg("ax"))}'); return i + 1
        if op == 'cbw': return i + 1
        if op in ('les',):
            v = s.operand(ops[1], note); p = mem(v, '' if v[1] == 'imp' else 'L:')
            s.setreg(a, ops[0], ('lo', p)); s.R['es'] = ('hi', p); return i + 1
        if op == 'mov':
            y = s.operand(ops[1], note); d = ops[0]
            if d in REG16 or d in R8: s.setreg(a, d, y); return i + 1
            if d in ('es',): s.R['es'] = y; return i + 1
            if d == 'ds': return i + 1
            x = s.operand(d, note)
            # two word stores make one long store
            m2 = re.match(r'mov (WORD PTR .*|\w\w:0x\w+),(.*)$', nxt)
            if m2 and x[0] == 'm':
                nn = rows[i + 1][3]; x2, y2 = s.operand(m2[1], nn), s.operand(m2[2], nn)
                if x2[0] == 'm' and x2[1:3] == x[1:3] and abs(x2[3] - x[3]) == 2:
                    lo, hi, L = (y, y2, x) if x2[3] > x[3] else (y2, y, x2)
                    p = pair(lo, hi)
                    if p: s.emit(a, f'{mem(L, "L:")} = {p}'); s.kill(mem(L)); return i + 2
            s.store(a, x, fmt(y), ':=' if ops[1] in REG16 and y[0] == 'i' else '='); return i + 1
        if op == 'lea':
            v = s.address('ss' if 'bp' in ops[1] else None, ops[1], '')
            if v[1] == 'ss': r = ('ssa', v[3], v[2]) if v[2] else ('lea', v[3])
            else: r = ('dsa', v[3], v[2])
            s.setreg(a, ops[0], r); return i + 1
        if op == 'imul' and len(ops) == 3 or op == 'imul' and len(ops) == 2:
            y = s.operand(ops[1] if len(ops) == 3 else ops[0], note); k = s.operand(ops[-1], note)
            s.setreg(a, ops[0], ('s', f'{fmt(y)}*{fmt(k)}' if k[0] == 'i' else f'({fmt(y)}*{fmt(k)})')); return i + 1
        if op in ('imul', 'mul', 'idiv', 'div'):
            y = fmt(s.operand(ops[0], note)); x = fmt(s.reg('ax')).removeprefix('(long)')
            if 'mul' in op: s.R['ax'] = ('lo', f'({x}*{y})'); s.R['dx'] = ('hi', f'({x}*{y})')
            else: s.R['ax'] = ('s', f'({x}/{y})'); s.R['dx'] = ('s', f'({x}%{y})')
            return i + 1
        if op in ('xor', 'sub') and ops[0] == ops[1]: s.setreg(a, ops[0], ('i', 0)); return i + 1
        if op in ('inc', 'dec'):
            d = ops[0]
            if d in ('si', 'di'): s.emit(a, f'{d}{"++" if op == "inc" else "--"}'); s.kill(d)
            elif d in REG16: s.R[d] = ('s', f'({fmt(s.reg(d))}{"+" if op == "inc" else "-"}1)')
            else: x = fmt(s.operand(d, note)); s.emit(a, f'{x}{"++" if op == "inc" else "--"}'); s.kill(x)
            s.flag = ('cmp', s.operand(d, note), ('i', 0), '', op); return i + 1
        if op in ('neg', 'not'):
            d = ops[0]; v = ('s', ('-' if op == 'neg' else '~') + fmt(s.operand(d, note)))
            if d in REG16: s.setreg(a, d, v)
            else: s.store(a, s.operand(d, note), fmt(v))
            return i + 1
        if op in ('add', 'sub', 'adc', 'sbb', 'and', 'or', 'xor', 'shl', 'sar', 'shr'):
            d = ops[0]; x = s.operand(d, note); y = s.operand(ops[1], note) if len(ops) > 1 else ('i', 1)
            sign = {'add': '+', 'sub': '-', 'and': '&', 'or': '|', 'xor': '^', 'shl': '<<', 'sar': '>>', 'shr': '>>>', 'adc': '+c', 'sbb': '-c'}[op]
            # 32-bit: add/adc, sub/sbb
            if op in ('adc', 'sbb') and last and last[0] == ('add' if op == 'adc' else 'sub'):
                _, ld, lx, ly = last; p, q = pair(lx, x), pair(ly, y)
                p = p or f'LONG({fmt(lx)},{fmt(x)})'; q = q or f'LONG({fmt(ly)},{fmt(y)})'
                if d in REG16:
                    e = f'({p}{sign[0]}{q})'; s.setreg(a, ld, ('lo', e)) if ld not in ('si', 'di') else s.emit(a, f'{ld}:{d} = {e}'); s.setreg(a, d, ('hi', e))
                else:
                    s.out.pop(); s.emit(a, f'{p} {sign[0]}= {q}'); s.kill(p)
                return i + 1
            s.last = (op, d, x, y)
            s.flag = ('cmp', ('s', f'{fmt(x)} {sign} {fmt(y)}'), ('i', 0), '', op)
            if d in ('si', 'di'): s.emit(a, f'{d} {sign}= {fmt(y)}'); s.kill(d); return i + 1
            if d in REG16:
                if op == 'add' and y[0] in ('m', 'lo') and x[0] in ('s',): x, y = y, x
                if op == 'add':
                    if y[0] == 'i' and x[0] != 'i' and x[0] not in ('m', 'lo', 'sum', 'lea'):
                        v = ('dsa', y[1], fmt(x)) if y[1] > 0x90 and y[1] < 0xff00 else ('s', f'({fmt(x)}+{fmt(y)})')
                    elif x[0] == 'dsa': v = ('dsa', x[1], x[2] + '+' + fmt(y))
                    elif y[0] == 'dsa': v = ('dsa', y[1], y[2] + '+' + fmt(x))
                    elif x[0] == 'lea' : v = ('ssa', x[1], fmt(y))
                    elif x[0] == 'ssa': v = ('ssa', x[1], x[2]+'+'+fmt(y))
                    elif x[0] in ('m', 'lo'): v = ('sum', x, fmt(y))
                    elif x[0] == 'sum': v = ('sum', x[1], x[2] + '+' + fmt(y))
                    else: v = ('s', f'({fmt(x)}+{fmt(y)})')
                else: v = ('s', f'({fmt(x)}{sign}{fmt(y)})')
                s.setreg(a, d, v); return i + 1
            if d in R8: s.setreg(a, d, ('s', f'({fmt(x)}{sign}{fmt(y)})')); return i + 1
            s.emit(a, f'{fmt(x)} {sign}= {fmt(y)}'); s.kill(fmt(x)); return i + 1
        s.emit(a, '?? ' + t + (' ;' + note if note else '')); return i + 1

    def store(s, a, x, y, eq='='):
        s.emit(a, f'{fmt(x)} {eq} {y}'); s.kill(fmt(x))

    def helper(s, i, note):
        a = s.rows[i][0]; h = note[2:].rstrip('@')
        ax, dx, bx, cx = (s.reg(r) for r in ('ax', 'dx', 'bx', 'cx')); P = lambda l, h: pair(l, h) or f'LONG({fmt(l)},{fmt(h)})'
        if h == 'LXMUL':
            e = f'({P(ax, dx)} * {P(bx, cx) if pair(bx, cx) else P(cx, bx)})'
        elif h in ('LDIV', 'LUDIV', 'LMOD', 'LUMOD'):
            w = s.st[-4:]; s.st = s.st[:-4]
            e = f'({P(w[3], w[2])} {("u" if "U" in h else "") + ("/" if "DIV" in h else "%")} {P(w[1], w[0])})'
        elif h in ('LXURSH', 'LXRSH', 'LXLSH'): e = f'({P(ax, dx)} {h} {fmt(s.reg("cl"))})'
        else: e = f'{h}(..)'
        s.R = {'ax': ('lo', e), 'dx': ('hi', e)}; return i + 1

    def goto(s, a, t):
        if s.st: s.emit(a, f'    ~{t:x} stack: ' + ', '.join(MSG.get(v[1], '?') + f'={v[1]}' if v[0] == 'i' and len(s.st) == 1 else fmt(v) for v in s.st[::-1]))
        for r in ('ax', 'dx', 'bx', 'cx'):
            if r in s.L.get(t, ()) and len(s.targets.get(t, ())) > 0 and r in s.R and s.L[t] and not (r == 'dx' and s.R[r][0] == 'hi') and s.ret_only(t) is False: s.emit(a, f'    ~{t:x} {r} = {fmt(s.R[r])}')
        s.states.setdefault(t, []).append((dict(s.R), list(s.st)))

    def ret_only(s, t): return False

    def jump(s, i):
        rows = s.rows; a, n, t, note = rows[i]; op, _, rest = t.partition(' ')
        if op == 'jmp':
            m = re.match(r'0x([0-9a-f]+)$', rest)
            if m: s.goto(a, int(m[1], 16)); s.emit(a, f'goto {m[1]}')
            else: s.emit(a, 'switch ' + rest + ' bx=' + fmt(s.reg('bx')))
            s.dead = True; return i + 1
        T = int(rest, 16); f = s.flag or ('cmp', ('s', '?'), ('s', '?'), '', '')
        C = {'je': '==', 'jne': '!=', 'jl': '<', 'jge': '>=', 'jle': '<=', 'jg': '>', 'jb': '<u', 'jae': '>=u', 'jbe': '<=u', 'ja': '>u', 'js': '<', 'jns': '>='}
        # long comparison: cmp hi; j; (j;) cmp lo; j
        k = i + 1
        while k < len(rows) and k < i + 2 and re.match(r'j\w+ 0x', rows[k][2]) and rows[k][0] not in s.targets and not rows[k][2].startswith('jmp'): k += 1
        if f[0] == 'cmp' and op not in ('je',) and k + 1 < len(rows) and rows[k][2].startswith('cmp') and re.match(r'j\w+ 0x', rows[k + 1][2]):
            o = rows[k][2][4:].split(','); x, y = s.operand(o[0], rows[k][3]), s.operand(o[1], rows[k][3])
            p, q = pair(x, f[1]), pair(y, f[2])
            if p and (q or y[0] == 'i'):
                j3, _, t3 = rows[k + 1][2].partition(' '); t3 = int(t3, 16)
                tg = [int(rows[z][2].split()[1], 16) for z in range(i, k)]
                other = [z for z in tg if z != t3]
                for z in tg + [t3]: s.goto(a, z)
                sg = '' if any(rows[z][2].split()[0] in ('jg','jl','jge','jle') for z in range(i, k)) else 'U'
                s.emit(a, f'if ({p} {C.get(j3, j3).rstrip("u")}{sg} {q}) goto {t3:x}' + (f' else goto {other[0]:x}' if other else ''))
                return k + 2
        x, y = f[1], f[2]
        if f[3] == 'test': c = f'({fmt(x)} & {fmt(y)}) {C.get(op, op)} 0'
        else: c = f'{fmt(x)} {C.get(op, op)} {fmt(y)}'
        s.goto(a, T); s.emit(a, f'if ({c}) goto {T:x}'); return i + 1

    def finish(s):
        body = '\n'.join(t for _, t in s.out); res = []
        for a, t in s.out:
            if t == 'LABEL': res.append(f'{a:x}:'); continue
            m = re.match(r'(r\d+) = (.*)$', t)
            if m and len(re.findall(r'\b' + m[1] + r'\b', body)) == 1: t = m[2]
            res.append('  ' + t)
        return tidy(res)


ANAMES = {}


def main():
    F = common.functions(HERE / PATH); starts = {f[0][0]: i for i, f in enumerate(F)}
    for i, f in enumerate(F):
        ANAMES[FN.get(i, f'f{i}')] = max([0] + [(int(x, 16) - 4) // 2 for r in f for x in re.findall(r'\[bp\+0x(\w+)\]', r[2])])
    want = []
    for w in sys.argv[1].split(','):
        a, _, b = w.partition('-'); want += range(int(a), int(b or a) + 1)
    for i in want:
        if i == LIC: pass
        print(f'==== {FN.get(i, "f%d" % i)} (f{i}) {F[i][0][0]:x}')
        print('\n'.join(Fold(F[i], starts, i).run()))


if __name__ == '__main__': main()
