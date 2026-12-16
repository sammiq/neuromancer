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

1. `cl /c /Fa` compiles each `src/common/*.c` and `src/dos/*.c` file to an
   assembly listing, using the switches named on the file's first line
   (`/* cflags: ... */`).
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
src/common/*.c         the game's C sources, written to be portable (see below)
src/common/port.h      FAR and PLAT_DOS; platform.h: what a port must provide
src/dos/*.c            C that only the DOS version has (the setup screen)
src/dos/*.asm          hand-written assembly and the program's data
                       (data.asm, strings.asm, entries.asm, fardata.asm, ...)
src/dos/symbols.txt    every function and variable at its original address
src/dos/relocs.txt     the original order of the relocation table
src/dos/content/       game content exported from your copy (not in git)
tools/build_dos.sh     the build
tools/extract_dos.sh   unpacks NEURO.EXE and the resources in the DAT files to work/dos
tools/asmcheck.sh      assembles one .asm file and compares it with the original
tools/check_portable.sh  compiles src/common for a non-DOS target (host cc, syntax only)
tools/test_*.sh        the ports' tests: interpreter, music driver, room and site code
tools/scripts/         the build's helpers, plus tools used during decompilation
                       (objcmp.py, dis2masm.py, libscan.py, ...)
orig/                  your game files (not in git)
work/                  everything generated (not in git)
```

## Portable code

The game's C lives in `src/common` and is written so that it can also be
compiled for other platforms, while the DOS build stays byte-identical:

- `port.h` sets `PLAT_DOS` when the compiler is Microsoft C (which predefines
  `MSDOS`). It defines `FAR` as `far` there and as nothing elsewhere, so far
  pointers become ordinary pointers on flat-memory systems.
- DOS-only code is in `#ifdef PLAT_DOS` blocks: BIOS keyboard and disk
  calls, DOS file handles, and loading the video driver at a segment
  boundary. The `#else` side calls the small interface in
  `src/common/platform.h`. The same applies where MSC 5.0 accepted
  something standard C does not (a cast as an lvalue, unprototyped
  declarations whose absence of a prototype shapes the code MSC produces).
- Microsoft C library functions other libraries lack (`stricmp`, `strcmpi`,
  `strupr`) are mapped by `port.h` to standard-C versions in
  `src/common/compat.c`, which is empty on DOS.
- `tools/check_portable.sh` compiles the non-DOS side with the host C
  compiler, checking syntax and types only.

- `port.h` also gives DOS-sized integers (`i16`, `u16`, `i32`) for
  everything that reads game bytes, and `DOS_LAYOUT_BEGIN`/`END`, which
  give structures that overlay game data MSC's 2-byte packing on other
  compilers.
- Room blocks and site scripts hold 16-bit addresses in the DOS data
  segment, and save games keep some of them. On a port, that data lives
  in one 64 KB array, `ds_arena`, with each variable at its DOS offset
  (pointer variables and pointer tables stay native).
  `DS_PTR(off)` and `DS_OFF(p)` convert between such addresses and
  pointers; on DOS they are plain casts.
- Room blocks and site scripts also contain small pieces of 8086 machine
  code, which call the game back. A port runs C versions of them
  (`src/common/scripts.c`, through `script_call`): 143 routines, each
  recognised by its offset in the block and a checksum of the bytes it
  runs, so the game's own blocks are read as they are and no text or table
  of theirs is copied. `tools/scripts/script_table.py` finds the routines in
  your resources and prints that table. Code without a C version, as in
  another release, runs in an 8086 interpreter (`cpu_run`, in
  `src/common/cpu8086.c`): its far calls to the game go through an address
  whose segment is `CPU_TRAP_SEG`, which the interpreter turns into a call
  of `site_handler`. `NEURO_EMULATE_SCRIPTS=1` interprets all of it. The
  room scripts' comparison ops, assembly on DOS, are C for ports
  (`src/common/scriptops.c`).
  `tools/test_cpu.sh` tests the interpreter (on an x86-64 Linux host, using
  the host CPU as the reference): millions of random instructions, every
  addressing mode, the string instructions, calls and the trap.
  `tools/test_scripts.sh` runs every C routine and the block's own code in
  the interpreter from the same random states (2000 each) and compares the
  whole data segment and every call to `site_handler`; it reads your
  unpacked image and resources at run time.

A port provides the `platform.h` functions, plus everything that is assembly on DOS
(`src/dos/*.asm`: drawing, the resource unpacker, sound, timers, mouse and
file access) and `setup_screen`. It also needs to place `ds_arena`'s
variables at their offsets, build its own versions of the data tables that
hold pointers (such as the walk animations), and it targets little-endian
hosts that allow unaligned access.

A port keeps save games in its own files and layout (`plat_save_open`):
the window and panel records in a save hold native pointers, so saves do
not move between DOS and a port. The DOS game keeps them inside
`NEURO1.DAT`.

Still open: other `int` variables may assume 16 bits where they hold game
data.

## SDL3 port (work in progress)

`src/sdl3` is a port to Linux (and later other systems) using SDL3. It
builds with CMake from `src/common` and the port's own files:

```sh
tools/extract_dos.sh                  # once: unpacks your NEURO.EXE into work/dos
cmake -B build/sdl3 -G Ninja
cmake --build build/sdl3
build/sdl3/neuromancer orig/dos       # the folder with NEURO1.DAT and NEURO2.DAT
```

The game's data (its tables, text and starting variables) comes from your
own `NEURO.EXE`: `tools/scripts/gen_port_data.py` turns the unpacked image
into an array with every DOS variable at its DOS address. The code is left
out. That data is built into the executable, which is therefore for your
own use only; `build/` is never committed.

So far the port starts up and draws the title screen and its first menu.
The resource unpacker and the sprite layers, blitter and text drawing are
C versions of the DOS assembly (`src/common/unpack.c`, `layers.c`); text
uses SDL's built-in 8x8 font, as the BIOS font of a PC is not available.
The keyboard works as the PC BIOS's did (scan code and ASCII
for each key), and the mouse as the DOS mouse driver's, in the game's
320x200 coordinates whatever the window's size. A new game starts and
runs its rooms: the room scripts and the C versions of the rooms' code run, so walking
about, people talking, moving between rooms and using items work
(`src/common/items.c` is the C version of `src/dos/items.asm`). Sound is
the PC speaker music driver in C (`src/common/sound.c`, from
`src/dos/sound.asm`), run on its own data in your image and played as a
square wave through SDL (`src/sdl3/audio.c`); Ctrl-S turns it off and on,
as on DOS. The other routines that are assembly on DOS are stubs
(`src/sdl3/stubs.c`) that report the first call to each.

For testing, with `SDL_VIDEO_DRIVER=dummy` needing no display:

- `NEURO_SHOT=screen.bmp` saves the screen after 3 seconds
  (`NEURO_SHOT_MS`) and quits.
- `NEURO_EVENTS` plays a list of timed events, as "MS:ACTION" separated by
  ";": `move:X,Y` (window), `at:X,Y` (game screen), `click:B`, `down:B`,
  `up:B` (left, right, middle), `key:NAME`, `shift:NAME` (SDL key names),
  `shot:FILE`, `log` (the game's mouse position and buttons) and `quit`.
  For example
  `NEURO_EVENTS="1500:at:60,163;1900:click;3000:shot:menu.bmp;3100:quit"`.
- `NEURO_WINDOW=WxH` sets the window's starting size.
- `NEURO_WAV=sound.wav` records what is played; `SDL_AUDIO_DRIVER=dummy`
  needs no sound device.
- `NEURO_EMULATE_SCRIPTS=1` runs the room blocks' and site scripts' own
  8086 code in the interpreter instead of its C versions, to compare.

`tools/test_sound.sh` checks the music driver against the DOS driver's own
code, run in the 8086 interpreter from your unpacked `NEURO.EXE`: every
song, tick by tick.

## Status

- **Portable base:** the game's C is in `src/common` and compiles for
  non-DOS targets.
- **SDL3 port:** draws, takes mouse and keyboard input, runs rooms with
  their scripts and 8086 code, uses items and plays sound; thorough
  testing of the whole game to come.
- **DOS:** complete. All of the program's code and data are rebuilt from
  source, and the output matches the original exactly. Ongoing work is
  readability: better names, and the structure of the remaining content
  tables.
- **Commodore 64 and Amiga:** surveyed only. The DOS version is a close port
  of the C64 game and uses the same room script bytecode. The Amiga version
  is a separate rewrite in 68000 assembly.
