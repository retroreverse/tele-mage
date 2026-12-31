"""Build NFOTM.DLL (Tele-Mage 2.20, DOS) from SRC/ and compare it with the released one.

    python3 -I build.py      # exit 0 only if the DLL is byte-identical

Deletes obj/, out/ and ref/ first.  Then, in headless DOSBox Staging: BBSMSX makes the message numbers (NFOTM.H) of
the release's NFOTM.MSG, Borland C++ 4.52 BCC compiles with the options of the Worldgroup 2 SDK's own MAKDLL.CFG, and
TLINK 7.00 links after Phar Lap's stock C0PHDLL.OBJ.  out/NFOTM.DLL is what TLINK wrote; nothing is changed after it.
"""
import os, shutil, subprocess, sys
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE))
import archive

SRC, OBJ, OUT, REF = (HERE / d for d in ('SRC', 'obj', 'out', 'ref'))
RESEARCH = Path(os.environ.get('RETRO_WORKSPACE', '.')) / 'research'
KIT, KIT6 = RESEARCH / 'wg200-patches', RESEARCH / 'point-patches-fromtag/work/td/build/drive'
MOUNTS = {
    'b': KIT / 'toolchain/BC45',                # Borland C++ 4.52: BCC, TLINK 7.00
    'p': KIT / 'toolchain/PHAR312',             # Phar Lap 286|DOS-Extender SDK
    's': KIT / 'work/base200/src',              # Worldgroup 2.00 SDK headers, MAKDLL.CFG
    'l': KIT / 'toolchain/WG20DLIB',            # Worldgroup 2.00 SDK import libraries
    'k': KIT6 / 'BBSV6',                        # BBSMSX.EXE
    'e': RESEARCH / 'etele-wg2/work/flat622',   # Entertainment Teleconference 6.22: FLASH.H, ETLAPI.H
    'i': RESEARCH / 'etele-wg2/build/lib',      # its import library, made by IMPLIB from its .DEF
    'w': OBJ,
}
TOOLS = {'b/BIN/BCC.EXE': 'd9ac724e30c19492', 'b/BIN/TLINK.EXE': '9e6a56c81c8fd8b2',
         'p/BC4/LIB/C0PHDLL.OBJ': 'dcfbc031cab0ca55', 'p/BC4/LIB/PHAPI.LIB': '9a3858381611d55b',
         'l/GALIMP.LIB': 'ca6ef38bf659f1de', 'l/GSBLIMP.LIB': 'dfaffac657aa3183',
         's/makdll.cfg': '327bb08fcbd62cc6', 's/majorbbs.h': 'cac7f2fd8e70387d', 's/gcomm.h': '0eb54df90a0e6ef0',
         'k/BBSMSX.EXE': 'dec916da1c16a9a5', 'i/GALETL622.LIB': '684933e931859f48'}
UNITS = ['MAGE']


def put(name, lines):
    (OBJ / name).write_text('\r\n'.join(lines) + '\r\n', newline='')


def stage():
    for d in (OBJ, OUT, REF): shutil.rmtree(d, ignore_errors=True); d.mkdir()
    for tool, sha in TOOLS.items():
        found = sha256((MOUNTS[tool[0]] / tool[2:]).read_bytes()).hexdigest()
        assert found.startswith(sha), f'{tool} is not the expected file'
    for n in ('NFOTM.DLL', 'NFOTM.MSG'): (REF / n).write_bytes(archive.read(n))
    (OBJ / 'NFOTM.MSG').write_bytes(archive.read('NFOTM.MSG'))
    shutil.copyfile(MOUNTS['i'] / 'GALETL622.LIB', OBJ / 'GALETL.LIB')      # the name is too long for DOS
    for f in SRC.iterdir(): (OBJ / f.name).write_bytes(f.read_bytes().replace(b'\n', b'\r\n'))
    # The SDK's options, minus its -n output directory.  -g0 lifts its limit on the number of warnings.
    cfg = (MOUNTS['s'] / 'makdll.cfg').read_text('latin1').replace('\x1a', ' ').split()
    put('COMPILE.CFG', [t for t in cfg if not t.startswith(('-n', '-g'))] + [r'-IW:\;S:\;E:\;B:\INCLUDE;P:\INC', '-g0'])
    put('TURBOC.CFG', []); put('TLINK.CFG', [])     # so that the ones beside BCC and TLINK are not used
    put('BUILD.LNK', [r'P:\BC4\LIB\C0PHDLL +'] + [u + ' +' for u in UNITS[:-1]] + [UNITS[-1], 'NFOTM', 'NFOTM /m',
                      r'P:\BC4\LIB\PHAPI L:\GALIMP L:\GSBLIMP GALETL /Twd /s /n', 'NFOTM'])
    put('RUN.BAT', ['@echo off', r'set PATH=B:\BIN', r'K:\BBSMSX NFOTM > MSX.LOG'] +
        [f'BCC @COMPILE.CFG {u}.C > {u}.LOG' for u in UNITS] +
        ['TLINK @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto end', 'echo ok > LINK.OK', ':end'])


def main():
    stage()
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    args = ['timeout', '900', 'dosbox-staging', '--noprimaryconf', '--nolocalconf']
    for s in ('output=surface', 'nosound=true', 'cpu_cycles=max', 'memsize=32'): args += ['-set', s]
    for d, p in MOUNTS.items(): args += ['-c', f'mount {d} {p}' + (' -ro' if d != 'w' else '')] if d != 'i' else []
    args += ['-c', 'w:', '-c', 'call RUN.BAT', '-c', 'exit']
    with (OBJ / 'dosbox.log').open('w') as f:
        rc = subprocess.run(args, env=env, stdout=f, stderr=subprocess.STDOUT).returncode
    failed = 0
    for n in UNITS + ['LINK']:
        log = OBJ / (n + '.LOG')
        lines = log.read_text('cp437').splitlines() if log.exists() else ['Error: not run']
        errors = [l for l in lines if l.startswith(('Error', 'Fatal', 'Undefined'))]
        warnings = [l for l in lines if l.startswith('Warning')]
        failed += bool(errors)
        print(f'{n}: {len(errors)} errors, {len(warnings)} warnings')
        for l in errors[:30] + warnings[:40]: print('    ' + l)
    if rc or failed or not (OBJ / 'LINK.OK').exists(): print('build FAILED'); return 1
    shutil.copyfile(OBJ / 'NFOTM.DLL', OUT / 'NFOTM.DLL')
    sys.stdout.flush()
    return subprocess.run([sys.executable, '-I', '-B', str(HERE / 'compare.py')]).returncode


if __name__ == '__main__':
    sys.exit(main())
