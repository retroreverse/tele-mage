"""asm.py N[,N] [DLL]: listing of functions of segment 2.  In the licence check (f20) constants are masked."""
import common, sys, re
for n in map(int,sys.argv[1].split(',')):
    print(f'---- f{n}')
    for r in common.functions(sys.argv[2] if len(sys.argv)>2 else 'ref/NFOTM.DLL')[n]:
        t=r[2]
        if n in common.LICENCE: t=re.sub(r'(,|push )(-?0x[0-9a-f]+)$',r'\1#',t)
        print(f'{r[0]:04x} {t}'+(f' ;{r[3]}' if r[3] else ''))
