/* platform.h: what a port (anything but the DOS original) provides for the
 * game's portable C, in place of the DOS and BIOS calls the original makes
 * inside "#ifdef PLAT_DOS" blocks.  Never seen by the DOS build.
 *
 * Besides these, a port implements the routines that are hand-written
 * assembly on DOS (the .asm files in src/dos) and have no C version in
 * src/common yet: sound, file reads and writes on a handle, the mouse,
 * timers, and the C functions kept in src/dos (setup_screen).  Layers,
 * drawing and the resource unpacker are in src/common (layers.c,
 * unpack.c). */

#ifndef PLATFORM_H
#define PLATFORM_H

/* Files.  Paths are as the game builds them, DOS style ("A:neuro1.dat"):
 * a port maps them to its own.  mode: 0 read, 2 read and write.  Returns
 * 0 on success and sets *handle, as DOS's _dos_open does. */
int plat_open(char *path, int mode, i16 *handle);
void plat_close(int handle);

/* Save games.  The DOS game keeps them inside NEURO1.DAT; a port keeps
 * its own, in its own layout (window and panel records hold native
 * pointers), so they are not interchangeable with DOS ones.  Opens save
 * slot 0-3 for writing (write 1) or reading (write 0) and sets *handle
 * for file_read/file_write; returns 0 on success. */
int plat_save_open(int slot, int write, i16 *handle);

/* The drive the game started from, 1 for A:, as DOS reports it. */
int plat_drive(void);

/* The keyboard: a key is waiting (key_waiting).  plat_read_key returns it
 * as the BIOS does: ASCII code in the low byte, scan code in the high
 * byte; plat_shift_state the BIOS shift flags (bit 0 right shift, 1 left
 * shift, 2 Ctrl, 3 Alt). */
unsigned plat_read_key(void);
unsigned plat_shift_state(void);

/* Room blocks and site scripts carry 8086 code.  plat_run_code runs it
 * from DS offset off in ds_arena (with an 8086 interpreter) until its
 * final far return.  The code calls the game back with a far call through
 * the address the game stores in the block's header: PLAT_TRAP_SEG:0000.
 * The port catches a far call to that segment and calls site_handler with
 * the five words on the 8086 stack as its arguments. */
#define PLAT_TRAP_SEG 0xFFFF
void plat_run_code(u16 off);

/* The screen: show the w x h area at x, y of pix (stride bytes a row), one
 * byte a pixel, colours 0-15 (the standard 16 CGA/EGA/VGA colours).  The
 * game composes its screen itself (layers.c) and calls this for each area
 * it changes. */
void plat_show(int x, int y, int w, int h, const unsigned char *pix, int stride);

/* An 8x8 font, 256 characters of 8 bytes, a row a byte, the leftmost pixel
 * in the top bit: on DOS the one in the PC's BIOS. */
const unsigned char *plat_font8x8(void);

/* Graphics: set up drawing for video_mode (the DOS build loads one of the
 * video drivers named in drv_names here) and point text_font and
 * wide_font at the two fonts. */
void plat_gfx_init(int video_mode);

#endif
