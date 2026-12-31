# Tele-Mage (`NFOTM.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Tele-Mage |
| **DLL / Binary ID(s)** | `NFOTM.DLL` |
| **Version(s)** | v2.20 (MBBS/WG DOS + Worldgroup 3.x NT Port) |
| **DOS Platform** | Yes (BC++ 4.52 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32 port via `nt/`) |
| **DOS Byte-Exact** | Tier 1 — Whole-DLL Exact (`cmp -s` exit 0) |
| **NT Byte-Exact** | N/A (new Worldgroup 3.x NT port) |
| **Humanization** | Full (terse comments) |
| **Source Unification** | Unified `SRC/` (`#ifdef GCWINNT`) + `nt/` compat layer |
| **Support Utilities** | None |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Worldgroup 3.x NT Port Notes

- `nt/wg3_compat.c` + `nt/wg3_compat.h` provide the Worldgroup 3.x NT DFA Btrieve wrappers and a dynamic `GALTELE.DLL` Teleconference hook bridge (hooking `module[tlcstt]->sttrou` and resolving `_GetTeleState`, `_tlcUserInChannel`, `_tlcChannelGetFirst`/`Next`, `_tlcUserGetChatUser`, and `_tlcPrivateFromUser` at runtime).
- On-disk Btrieve record structs (`struct record` = 100 bytes, `struct old_record` = 50 bytes) are `#pragma option -a1` packed with 16-bit `short` fields under `GCWINNT` and compile-time size-checked for full database compatibility with DOS `NFOTMPLY.DAT`.
- See `RELEASE_NOTES.md` for full NT port details and drop-in installation instructions.

## Known Original Bugs & DOS/NT Notes

> Preserved verbatim to maintain byte-exactness (`cmp -s` exit 0) against the original binary.

- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Files:*
    - `mage_input`, "start" while a game runs: `handled = 1` appears twice in a row.
    - `find_player`, `find_target`: every branch returns -1 itself.
    - `mage_helps_itself` returns early, `mage_reacts` nests everything below `if (!players[nterms].spell)`.

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
