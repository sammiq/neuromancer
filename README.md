# Neuromancer (DOS) — reconstructed source

A decompilation of the 1989 DOS release of *Neuromancer*, the game
developed by Interplay and published by Mediagenic (Activision), adapted
from the 1988 Commodore 64 original. The aim is source that rebuilds
the original program byte for byte:

- **C** (Microsoft C 5.0, small model) for the game logic, user interface,
  rooms, cyberspace and ICE combat.
- **Assembly** (MASM 5.0) for the hand-written parts: sprite layers and
  blitting, the Huffman unpacker for the game's resources, the PC speaker
  music driver and low-level BIOS/DOS helpers.
- **Data**: the program's tables and variables, with their layout and
  pointers.
- The **Microsoft C run-time library**, linked from your own MSC 5.0 install
  as it was originally.

`tools/build_dos.sh` compiles and links all of this. Its output is identical
to the original `NEURO.EXE`, byte for byte, including the EXEPACK
compression. Names of functions and variables are our own (the originals did
not survive) and many are still provisional.

## Disclaimer

**This repository does not contain the game.** You need your own copy of
*Neuromancer* for DOS, obtained separately and legitimately. Nothing here is a
substitute for it.

- No game files are included: no executable, data files, pictures, music or
  text. The game's own text, music and tables that live inside `NEURO.EXE`
  are kept out of the source. The build reads them from
  `src/dos/content/`, which you create from your own copy (see below).
- No Microsoft software is included. You need your own copies of Microsoft
  C 5.0 and MASM 5.0.
- This is an unofficial, non-commercial preservation and study project. It
  is not affiliated with or endorsed by Interplay, Activision, the author of
  the novel, or any rights holder. *Neuromancer* and related names belong to their
  respective owners.

## What you need

| Item | Where it goes | Notes |
| --- | --- | --- |
| Neuromancer for DOS: `NEURO.EXE`, `NEURO1.DAT`, `NEURO2.DAT` | `orig/dos/` (lower-case names) | The EXE is read once, to export the content. The DAT files are needed to play. |
| Microsoft C 5.0 | `tools/MSC50/` (`BIN`, `INCLUDE`, `LIB`) | `LIB` must hold the combined small-model library `SLIBCE.LIB`, which the MSC setup program builds. |
| Microsoft Macro Assembler 5.0 | `tools/MASM50/` (`BIN`) | |
| [emu2](https://github.com/dmsc/emu2) | on `PATH`, or set `EMU2` | Runs the DOS tools on Linux. |
| Python 3 | on `PATH` | Standard library only. |
| An EXEPACK unpacker run as `exepack -d IN OUT`, for example [exepack](https://www.bamsoftware.com/software/exepack/) | on `PATH`, or set `EXEPACK` | Only for the one-time content export. |

The target is the release whose `NEURO.EXE` has this SHA-256:

```
a35a19b91c470915c8cf6c89b8e997bd3adb22bb68e969f4c2f61c13ae25122e  NEURO.EXE
```

Other releases will not match.

## Building

1. **Export the game content** from your copy (once):

   ```sh
   tools/build_dos.sh --export-content
   ```

   This unpacks your `orig/dos/neuro.exe` into `work/dos/`. It writes the
   game's text, music and tables as readable assembler data to
   `src/dos/content/*.inc`, then builds.

2. **Build:**

   ```sh
   tools/build_dos.sh
   ```

   The output is `work/build/NEUROP.EXE`, the packed program, plus
   `work/build/NEURO.EXE` before packing. After step 1 the build reads
   nothing from the original EXE. If `orig/dos/neuro.exe` is present it then
   compares the two and prints `IDENTICAL`.

3. **Play:** copy `work/build/NEUROP.EXE` to `NEURO.EXE` next to your
   `NEURO1.DAT` and `NEURO2.DAT`, and run it in DOS or an emulator such as
   DOSBox.

### How the build works

1. `cl /c /Fa` compiles each `src/dos/*.c` file to an assembly listing, using
   the switches named on the file's first line (`/* cflags: ... */`).
   Optimisation differs from file to file, as it did in the original build.
2. `tools/scripts/gen_blob_asm.py` joins the listings, the hand-written
   `src/dos/*.asm` files and the content into one MASM module,
   `work/build/BLOB.ASM`. It places every function and object at its original
   address (`src/dos/symbols.txt`, `src/layout.json`), and `.ERRNZ` checks
   that every size is exact.
3. MASM assembles the module, and LINK links it with `SLIBCE.LIB`.
4. `tools/scripts/order_relocs.py` puts the relocation table in the original
   order (`src/dos/relocs.txt`), because EXEPACK keeps the order it is given.
5. `EXEPACK.EXE` packs the program, and the header checksum word is set to
   the shipped value.

## Layout

```
src/layout.json        segments of the program, as the original linker laid them out
src/dos/*.c            the game's C sources
src/dos/*.asm          hand-written assembly and the program's data
                       (data.asm, strings.asm, entries.asm, fardata.asm, ...)
src/dos/symbols.txt    every function and variable at its original address
src/dos/relocs.txt     the original order of the relocation table
src/dos/content/       game content exported from your copy (not in git)
tools/build_dos.sh     the build
tools/extract_dos.sh   unpacks NEURO.EXE and the resources in the DAT files to work/dos
tools/asmcheck.sh      assembles one .asm file and compares it with the original
tools/scripts/         the build's helpers, plus tools used during decompilation
                       (objcmp.py, dis2masm.py, libscan.py, ...)
orig/                  your game files (not in git)
work/                  everything generated (not in git)
```

## Status

- **DOS:** complete. All of the program's code and data are rebuilt from
  source, and the output matches the original exactly. Ongoing work is
  readability: better names, and the structure of the remaining content
  tables.
- **Commodore 64 and Amiga:** surveyed only. The DOS version is a close port
  of the C64 game and uses the same room script bytecode. The Amiga version
  is a separate rewrite in 68000 assembly.
