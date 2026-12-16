/* port.h: what differs between the platforms the game's C builds for.
 *
 * PLAT_DOS: the original, Microsoft C 5.0 for 16-bit DOS (which predefines
 * MSDOS).  The DOS build must stay byte for byte identical to NEURO.EXE, so
 * everything here is a macro or a preprocessor choice: no code of its own.
 *
 * FAR marks pointers and functions the DOS build keeps in other 64 KB
 * segments; elsewhere memory is flat and it means nothing.
 *
 * The C library: see below; compat.c has the DOS behaviour where it
 * differs.
 *
 * i16, u16, i32, u32: integers the size of DOS's int, unsigned, long and
 * unsigned long.  Game
 * data (the DAT files, scripts, tables, save games) is laid out with them,
 * so code that reads game bytes as numbers uses these, never int or long.
 *
 * The data arena.  Room blocks and site scripts hold 16-bit addresses in
 * DGROUP (the DOS data segment): script positions (kept in the room
 * objects), strings and state their 8086 code hands to the game, the
 * state array.  A port keeps DGROUP's plain data (no pointers) as one
 * 64 KB array, ds_arena, with each variable at its DOS offset
 * (symbols.txt), so those addresses work unchanged; save games write some
 * of its ranges whole.  Variables holding pointers, and the tables of
 * them, are the port's own, with native pointers.  DS_PTR(off) turns such an address into a
 * pointer, DS_OFF(p) a pointer into one.  On DOS both are plain casts.
 * The arena is little-endian, and 16-bit fields in it may be unaligned:
 * a port targets little-endian hosts that allow unaligned access (x86,
 * ARM), compiled with -fno-strict-aliasing.
 *
 * Structures that overlay game bytes are laid out as MSC lays them out
 * (fields on 2-byte boundaries): DOS_LAYOUT_BEGIN and DOS_LAYOUT_END
 * around their definitions give other compilers the same packing.
 *
 * Code that only makes sense on DOS (BIOS and DOS calls, segment
 * arithmetic, floppy disk checks) sits in "#ifdef PLAT_DOS" blocks; the
 * "#else" side calls the interface in platform.h, which a port provides. */

#ifndef PORT_H
#define PORT_H

#if defined(MSDOS) && !defined(PLAT_DOS)
#define PLAT_DOS 1
#endif

#ifdef PLAT_DOS
#define FAR far

typedef int i16;
typedef unsigned u16;
typedef long i32;
typedef unsigned long u32;

#define DS_PTR(off) ((char *)(off))
#define DS_OFF(p)   ((u16)(p))

#define DOS_LAYOUT_BEGIN
#define DOS_LAYOUT_END
#else
#define FAR

typedef short i16;
typedef unsigned short u16;
typedef int i32;
typedef unsigned int u32;

extern unsigned char ds_arena[];
#define DS_PTR(off) ((char *)ds_arena + (u16)(off))
#define DS_OFF(p)   ((u16)((char *)(p) - (char *)ds_arena))

#define DOS_LAYOUT_BEGIN _Pragma("pack(push, 2)")
#define DOS_LAYOUT_END   _Pragma("pack(pop)")

/* The C library.  The game declares what it uses itself, K&R style, as
 * MSC 5.0 allowed; elsewhere those declarations are left out and the
 * standard headers used.  Functions that behave differently, or that other
 * C libraries lack, are mapped to compat.c: */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define stricmp  compat_stricmp     /* not standard C */
#define strcmpi  compat_stricmp
#define strnicmp compat_strnicmp
#define strupr   compat_strupr
#define getch    compat_getch       /* conio.h: keyboard */
#define kbhit    compat_kbhit
#define sprintf  compat_sprintf     /* %ld is 32 bits (i32) */
#define printf   compat_printf
#define rand     compat_rand        /* MSC's generator, 0-32767 */
#define srand    compat_srand
int compat_stricmp(const char *a, const char *b);
int compat_strnicmp(const char *a, const char *b, int n);
char *compat_strupr(char *s);
int compat_getch(void);
int compat_kbhit(void);
int compat_sprintf(char *buf, const char *fmt, ...);
int compat_printf(const char *fmt, ...);
int compat_rand(void);
void compat_srand(unsigned seed);

/* Room blocks and site scripts carry 8086 code.  cpu_run (cpu8086.c) runs
 * it with an 8086 interpreter, from DS offset off in ds_arena until its
 * final far return.  The code calls the game back with a far call through
 * the address the game stores in the block's header: CPU_TRAP_SEG:0000,
 * which calls site_handler with the five words on the 8086 stack. */
#define CPU_TRAP_SEG 0xFFFF
void cpu_run(u16 off);
/* Run the code at offset off of the block at blk: its C version
 * (scripts.c) when the block holds code that has one, else cpu_run. */
void script_call(unsigned char *blk, u16 off);

/* The game's main() is game_main(): the port's own main() sets up first */
#define main game_main

#include "platform.h"
#endif

#endif
