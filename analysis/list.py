"""list.py: one line per function of the original: number, address, instructions, imports it calls.  LIC? = licence check."""
import common
F=common.functions('ref/NFOTM.DLL')
lic={i for i,f in enumerate(F) if any('_BTURNO' in r[3] or 'STGOPT' in r[3] for r in f)}
for i,f in enumerate(F):
    calls=[]
    for r in f:
        if r[3].startswith('_') or r[3].startswith('F_') : 
            if r[2].startswith('call') and r[3] not in calls: calls.append(r[3])
    print(i,hex(f[0][0]),len(f),'LIC?' if i in lic else '',f[0][2],' '.join(calls)[:110])
import sys
