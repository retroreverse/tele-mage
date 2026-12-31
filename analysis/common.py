"""Shared set-up for the analysis scripts: this release's import names, the rows of code segment 2, its functions."""
import os
import re, sys
from pathlib import Path
sys.dont_write_bytecode = True
LICENCE = {20}
HERE = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(HERE), str(HERE / 'analysis')]
import dis
from ne import NE
dis.LIBS = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research/wg200-patches/toolchain/WG20DLIB'
dis.IMP = dis.imports_wg12()


def listing(path, seg):
    """dis.listing, with the tables of sparse switches decoded: mov cx,COUNT; mov bx,TABLE; ... jmp cs:[bx+2*COUNT]."""
    ne = NE(path); rows = dis.listing(path, seg); out = []; tables = []
    for i, r in enumerate(rows):
        m = re.match(r'mov cx,0x([0-9a-f]+)', r[2]); q = rows[i + 1][2] if i + 1 < len(rows) else ''
        k = re.match(r'mov bx,0x([0-9a-f]+)', q)
        if m and k and 'cs:[bx]' in rows[i + 2][2]: tables.append((int(k[1], 16), int(m[1], 16)))
    pos = 0
    for t, n in tables:
        end = t + 4 * n
        rows = [r for r in rows if r[0] < t] + value_table(ne, seg, t, n) + list(dis.listing(path, seg, end))
    return rows


def functions(path, seg=2):
    ne = NE(path)
    """Lists of rows.  A function ends at a retf that no jump of it passes."""
    out = []; cur = []; far = 0; prev = ''
    rows = listing(path, seg)
    for r in rows:
        if cur and (prev == 'retf' or prev.startswith(('dw', 'case'))) and not r[2].startswith(('dw', 'db', 'case')) and r[0] > far:
            out.append(cur); cur = []
        cur.append(r); prev = r[2]
        m = re.match(r'j\w+ 0x([0-9a-f]+)$', prev)
        if m: far = max(far, int(m[1], 16))
        if prev.startswith('dw'): far = max(far, int(prev[5:], 16))
    return out + [cur]


def value_table(ne, seg, table, count):
    """A sparse switch: count values, then count addresses."""
    d = ne.segs[seg - 1]['data']; w = lambda p: d[p] | d[p + 1] << 8
    return [(table + 2 * i, 2, f'case {w(table + 2 * i)}: 0x{w(table + 2 * (count + i)):x}', '') for i in range(count)]
