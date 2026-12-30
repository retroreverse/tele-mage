# games/tele-mage-dos: HANDOFF (2026-12-23)

Tele-Mage 2.20 for DOS (`NFOTM.DLL`, InfoComm, 1996-04-01; The Major BBS 6.x / Worldgroup, a hook of the Entertainment
Teleconference). This is InfoComm's own release: the module definition file names Infocomm as developer.

**Status: byte-identical.** `out/NFOTM.DLL` is TLINK's own output, 84,117 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `f15da62b9a5fd7d6a15d96710b0c26799354d05768329cb8c21a2a5886817c5a`.

    python3 -I build.py       # deletes obj/, out/, ref/, extracts, rebuilds, compares; exit 0 = identical
    python3 -I compare.py     # whole file, then segment by segment

Archive (only read): `2 Modules/Games/Tele-Mage/Tele-Mage 2.20 DOS.zip`, in it `NFOTM.ZIP` with `NFOTM.DLL` and `NFOTM.MSG`.

| Seg | Object | Kind | Bytes | Data diff | Relocs | Reloc diff |
|---|---|---|---|---|---|---|
| 1 | C0PHDLL | code | 424 | 0 | 12 | 0 |
| 2 | MAGE | code | 53,526 | 0 | 1,882 | 0 |
| 3 | MAGE | data | 10,641 | 0 | 36 | 0 |
| 4 | C0PHDLL | data | 149 | 0 | 0 | 0 |
| 5 | C0PHDLL | stack | 0 | 0 | 0 | 0 |

Header and NE tables: 0 of 512 bytes differ. All 141 functions of segment 2 match.

## Files

- `SRC/MAGE.C`, `SRC/MAGE.H`, `SRC/NFOTM.DEF`: the module, in C, no inline assembly.
- `SRC/LICENSE.H`: constants of the registration check. **Do not publish or commit it**, nor `ref/`, `obj/`, `out/`
  (vendor files and builds).
- `archive.py`, `build.py`, `compare.py`, `ne.py` (NE reader).
- `analysis/`: `asm.py N` lists function N, `show.py N-M` lists it as folded expressions with our names, `fdiff.py [N]`
  compares function by function, `list.py` gives an overview. The constants of the registration check are masked.
  `dis.py` is the disassembler under them and masks nothing.

`NFOTM.H` (message numbers) is made from the release's `NFOTM.MSG` in each build.

## Toolchain (headless DOSBox Staging, tool folders mounted read-only; `build.py` checks the hashes)

| | |
|---|---|
| Compiler | Borland C++ 4.52 `BCC.EXE` (`d9ac724e30c1`), 16-bit huge model |
| Linker | TLINK 7.00 (`9e6a56c81c8f`), `/m /Twd /s /n` |
| Start-up | Phar Lap 286 `BC4\LIB\C0PHDLL.OBJ` (`dcfbc031cab0`) |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`); Worldgroup 2.00 `GALIMP.LIB`, `GSBLIMP.LIB`; `GALETL622.LIB` (`684933e93185`), an import library made from the .DEF of Entertainment Teleconference 6.22 |
| SDK | Worldgroup 2.00 headers and `MAKDLL.CFG`; `FLASH.H`, `ETLAPI.H` of Entertainment Teleconference 6.22; `BBSMSX.EXE` of the Major BBS 6.2 SDK |

Flags (`MAKDLL.CFG`): `-2 -P-c -d -mh! -h -Tt -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op` and warning switches.
`build.py` drops the SDK's `-n` output folder and adds `-g0`. The build has no warnings. Other compiler or SDK versions
were not tried.

## What is certain and what is not

The match proves code and data, not names, comments, layout, or the number of source files. The order of globals and
functions is that of the DLL. A few spellings follow the bytes, because the compiler shares blocks and addresses
differently otherwise:

- `mage_input`, "start" while a game runs: `handled = 1` appears twice in a row.
- `find_player`, `find_target`: every branch returns -1 itself.
- `mage_helps_itself` returns early, `mage_reacts` nests everything below `if (!players[nterms].spell)`.

`spare1`-`spare4` and `spare_text` are never used in the DLL; only their sizes are known.

## Found in the original, and kept

- `text_high_credits` shows the credits of the high player as a negative number.
- `init__mage`, upgrade of an old `NFOTM.DAT`: the default odds go to `player`, not to the new record.
- `text_top_score`, `text_score`: a long is printed with `%d`, so scores above 32,767 come out wrong.
- `mage_cast`: `!flags & PLAYING` is true only if no flag at all is set; a target out of the game is mostly not noticed.
- `mage_thinks`: moving the queue up reads one element too far, so `abort_at` and `hit_confusion` become its last plan.
- `mage_learns`: `hits / tries * 100` in integers gives only 0, 100, 200...
- `announce_game`: the bet shown to users outside the teleconference comes from the element after the last user.
- `summon`: if it fails, the computer mage and not the caster loses the spell.
- `mage_helps_itself`: armor, vanish and stealth are cast at the opponent.
- `game_tick` returns in several places without `rstmbk()`.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, apart from scratch files. Nothing
committed.
