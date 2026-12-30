"""Compare the code of NFOTM.DLL with the original function by function (jumps and calls made relative).
fdiff.py          one line per function that differs
fdiff.py N[,N]    the difference of functions N; never the licence check"""
import re, sys, difflib
import common
LICENCE = (19, 20)
def norm(rows, starts, data):
    text = lambda n: repr(data[n:data.index(b'\0', n)].decode('latin1')) if 0x1a46 <= n < len(data) else ''
    base = rows[0][0]; out = []
    for a, n, t, note in rows:
        m = re.match(r'(j\w+|dw|case \d+:) 0x([0-9a-f]+)$', t)
        if m: t = f'{m[1]} +{int(m[2], 16) - base:x}'
        m = re.match(r'call 0x([0-9a-f]+)$', t)
        if m: t = f'call f{starts.get(int(m[1], 16), m[1])}'
        t = re.sub(r'cs:\[bx[^\]]*\]', 'cs:[bx+T]', t)
        if re.match(r'S3:', note): note = 'S3'
        m = re.match(r'push 0x([0-9a-f]+)$', t)
        if m and out and out[-1] == 'push 0x0 ;seg S2': t = f'push f{starts.get(int(m[1], 16), m[1])}'
        m = re.match(r'(push|mov ax,|mov WORD PTR \[bp-0x\w+\],) ?0x([0-9a-f]{4})$', t)
        if m and (out and out[-1] in ('push ds', 'mov dx,ds') or m[1].startswith('mov W')) and text(int(m[2], 16)): t = f'{m[1]} {text(int(m[2], 16))}'
        out.append(t + (' ;' + note if note else ''))
    return out
def main():
    want = [int(n) for n in sys.argv[1].split(',')] if len(sys.argv) > 1 else None
    paths = [str(common.HERE / p) for p in ('ref/NFOTM.DLL', 'out/NFOTM.DLL')]
    da, db = (common.NE(p).segs[2]['data'] for p in paths)
    A, B = (common.functions(p) for p in paths)
    if not want: print(f'{len(A)}/{len(B)} functions')
    sa = {f[0][0]: i for i, f in enumerate(A)}; sb = {f[0][0]: i for i, f in enumerate(B)}
    bad = 0
    for i, (a, b) in enumerate(zip(A, B)):
        x, y = norm(a, sa, da), norm(b, sb, db)
        if want:
            if i in want and i not in LICENCE:
                print(f'--- f{i}')
                strip = lambda s: [re.sub(r'^(j\w+|dw|case \d+:) \+.*', r'\1', q) for q in s]
                for l in list(difflib.unified_diff(strip(x), strip(y), 'original', 'built', lineterm='', n=3))[2:220]: print(l)
        elif x != y:
            bad += 1
            r = difflib.SequenceMatcher(None, x, y, autojunk=False).ratio()
            print(f'  {i:3} {a[0][0]:04x}/{b[0][0]:04x}  {len(x)}/{len(y)} instructions  {r:.3f}')
    if not want: print(bad, 'differ')
main()
