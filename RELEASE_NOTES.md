# Tele-Mage v2.20 — Worldgroup 3.x NT Port (`NFOTM.DLL`)

Drop-in Worldgroup 3.x NT release of **Tele-Mage v2.20** (`NFOTM.DLL`), ported from the byte-exact DOS v2.20 source reconstruction (`byte-exact-4.52`).

## Changelog (NT Port)

- **Native 32-bit Win32 PE DLL (`NFOTM.DLL`)** compiled with Borland C++ 5.0 (`BCC32` + `TLINK32`) against the Worldgroup 3.x NT SDK (`WGSERVER.EXE`, `GALGSBL.dll`, `cw3220mt.DLL`, `KERNEL32.dll`), exporting `_init__mage @1`.
- **Worldgroup 3.x NT Teleconference (`GALTELE.DLL`) bridge (`nt/wg3_compat.c`):**
  - Replaces the DOS 16-bit `GALETL` hook API (`addhook`, `delhook`, `tlcpmt`, `tlcoff`/`chnlst`) by dynamically resolving `GALTELE.DLL` at runtime (`_GetTeleState`, `_tlcChannelGetFirst`, `_tlcChannelGetNext`, `_tlcUserInChannel`, `_tlcUserGetChatUser`, `_tlcPrivateFromUser`) and hooking `module[tlcstt]->sttrou` (chaining unhandled input back to `GALTELE`).
  - `GALTELE.MDF` declares `Replaces: GALTLC GALETL`, so the original `NFOTM.MDF` (`Requires: GALETL`) loads seamlessly on Worldgroup 3.x NT.
- **Packed Btrieve/DFA record compatibility:**
  - `struct record` (`NFOTMPLY.DAT`, `RECORD_SIZE == 100` bytes) and `struct old_record` (`NFOTM.DAT`, `OLD_RECORD_SIZE == 50` bytes) are explicitly `#pragma option -a1` packed with 16-bit `short` fields under `GCWINNT` and compile-time size-checked (`sizeof(struct record) == 100`, `sizeof(struct old_record) == 50`), preserving full binary compatibility with existing DOS player databases.
  - All Btrieve calls route through the Worldgroup 3.x NT DFA layer (`dfaOpen`, `dfaSetBlk`, `dfaRstBlk`, `dfaAcqEQ`, `dfaInsert`, `dfaUpdate`, `dfaDelete`, `dfaStepLO`, `dfaStepNX`, etc.).
- **256-line / NT user-table safety:**
  - Replaced direct `user[i]` / `other = user` indexing with `usroff(i)` and `usrcls` under `#ifdef GCWINNT`, and `struct ffblk` (`fnd1st`) for legacy `NFOTM.DAT` auto-migration.
- **DOS source preservation:**
  - All NT adaptations are cleanly isolated under `#ifdef GCWINNT` and `nt/`. The DOS target (`python3 build.py --target dos`) continues to build byte-exact (`cmp -s` exit 0 against the original 84,117-byte `NFOTM.DLL`).

## Installation (Worldgroup 3.x NT)

1. Extract all files from this ZIP into your Worldgroup 3.x NT program directory (e.g., `C:\WGSERV\`).
2. Ensure Worldgroup Teleconference (`GALTELE`) is installed and enabled.
3. Run `WGSSETUP` / Module Maintenance to verify `Tele-Mage` (`NFOTM`) is enabled, and configure options in `CNF` as desired.
4. Restart the Worldgroup server.

## Asset Manifest (Built vs. Copied)

| File | Origin | Size (bytes) | SHA-256 |
|---|---|---:|---|
| `NFOTM.DLL` | **Built** from `SRC/MAGE.C` + `nt/wg3_compat.c` (BC++ 5.0 Win32 PE) | 77,824 | `9b17f35785a45e76b4786b16950d43cfe7a9cc2f39076c84d8426e12de46f066` |
| `NFOTM.MCV` | **Built** from `NFOTM.MSG` via `WGSMSX.EXE` | 60,478 | `e2287c4b7af577e787489f29e485e55fc6a4232345121ecab556adad2fcb1268` |
| `NFOTM.MSG` | **Copied** verbatim from original `Tele-Mage 2.20 DOS.zip` (`NFOTM.ZIP`) | 100,907 | `b5a0d66d2bb189fb4410ff72306b6ef7383ce0328bb0b0cecb26ee00366abd9c` |
| `NFOTM.MDF` | **Copied** verbatim from original `Tele-Mage 2.20 DOS.zip` (`NFOTM.ZIP`) | 306 | `873c04cda68d31820a508fc846e0cca662f5e90d636c224593ae37c25f387e3c` |
| `NFOTMPLY.VIR` | **Copied** verbatim from original `Tele-Mage 2.20 DOS.zip` (`NFOTM.ZIP`) | 1,536 | `adfa6d3b26b1356dd60c4162f15656f29cacf14f8fb6ce76268d6942afc34e9d` |
| `NFOTM.RLN` | **Copied** verbatim from original `Tele-Mage 2.20 DOS.zip` (`NFOTM.ZIP`) | 6,880 | `6660193d5a7905a0e12afca47c754fc98fcd696cc413fedd7cb3dbe9948d1d24` |
| `RELEASE_NOTES.md` | **Built** (this document) | — | — |
