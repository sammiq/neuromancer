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

/* The screen: show the w x h area at x, y of pix (stride bytes a row), one
 * byte a pixel, colours 0-15 (the standard 16 CGA/EGA/VGA colours).  The
 * game composes its screen itself (layers.c) and calls this for each area
 * it changes. */
void plat_show(int x, int y, int w, int h, const unsigned char *pix, int stride);

/* Sound: the PC speaker.  sound.c is the DOS music driver; the platform
 * calls its sound_tick SOUND_TICK_HZ times a second (the rate the DOS
 * driver sets the timer to: 18.2 Hz times 13) and plays a square wave of
 * 1193182 / div Hz while the gate it returns is 3, silence otherwise.
 * plat_sound_lock/unlock keep sound_tick from running meanwhile. */
#define SOUND_TICK_HZ (1193182.0 / 0x13b1)
int sound_tick(unsigned *div);
void plat_sound_open(void);
void plat_sound_close(void);
void plat_sound_lock(void);
void plat_sound_unlock(void);

/* Wait for the next frame of the display (VGA's, 70 a second), showing
 * what has changed meanwhile.  On DOS the game's animations went at the
 * speed of the PC; a port paces some of them with this (the text scroll,
 * whose pace also lets a click end before the next page waits for one). */
void plat_wait_frame(void);

/* An 8x8 font, 256 characters of 8 bytes, a row a byte, the leftmost pixel
 * in the top bit: on DOS the one in the PC's BIOS. */
const unsigned char *plat_font8x8(void);

/* Graphics: set up drawing for video_mode (the DOS build loads one of the
 * video drivers named in drv_names here) and point text_font and
 * wide_font at the two fonts. */
void plat_gfx_init(int video_mode);

#endif
