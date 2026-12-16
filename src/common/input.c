/* cflags: /Zi */
#include "port.h"
/* Input polling and the game clock: CS:30BA-338E.
 * One original source file: nop pads mark both ends.  Compiled with /Zi
 * and no /O switch (frames kept, jumps to the epilogue kept), unlike
 * resfind.c which needs /Os.
 * Names are provisional, chosen from how the values are used. */

#ifdef PLAT_DOS
#include <bios.h>
#endif
#include <stdlib.h>

extern unsigned char mouse_buttons;     /* bit 0 left, bit 1 right */
extern i16 mouse_x, mouse_y;
extern i16 mouse_present;
extern char mouse_centre;
extern i16 last_key;
extern i16 sound_on;
extern i16 shift_state;
extern i16 paused;
extern i32 last_tick;
extern i32 clock_tick;
extern i16 clock_minutes;
extern char clock_hours;
extern char clock_day;
extern unsigned char clock_flag;
extern i16 clock_counter;
extern char clock_event;
extern i16 clock_stopped;
extern i16 health;
extern i16 health_max;
extern i16 health_drain;
extern i32 drain_timer;
extern i16 player_dead;
extern i16 busy;

extern i32 bios_ticks(void);
extern int key_waiting(void);
extern void poll_mouse(void);
extern void draw_cursor(int, int, int, int, int);
extern void flush_cursor(void);
extern void update_timers(void);
extern int key_event();
extern int menu_key_event();
extern void FAR sound_play(int);

int poll_input(void);
void update_mouse(void);
void FAR sound_event(int);

int get_key_event(void)
{
    int r;

    update_mouse();
    if (mouse_buttons & 1)
        return key_event(0);
    else if (last_key && (r = key_event(1, r = (unsigned char)last_key)) != -1) {
        last_key = 0;
        return r;
    }
    return -1;
}

int get_menu_event(void)
{
    int r;

    update_mouse();
    if (mouse_buttons & 1)
        return menu_key_event(0);
    else if (last_key && (r = menu_key_event(1, r = (unsigned char)last_key)) != -1) {
        last_key = 0;
        return r;
    }
    return -1;
}

int poll_input(void)
{
    i32 t;
    int unused1, unused2, unused3;  /* frame is 10 bytes; nothing uses these */

    if (!paused) {
        if ((t = bios_ticks()) != last_tick) {
            last_tick = t;
            rand();
            if (clock_tick + 20 < last_tick) {
                clock_tick = last_tick;
                if (++clock_minutes == 60) {
                    clock_minutes = 0;
                    if (++clock_hours == 24) {
                        clock_hours = 0;
                        clock_day++;
                        clock_flag ^= 1;
                        clock_counter = 0;
                        clock_event = -1;
                        sound_event(1);
                    }
                }
                if (!clock_stopped) {
                    health += 20;
                    if (health > health_max)
                        health = health_max;
                    if (health_drain)
                        health -= 40;
                } else {
                    if (--drain_timer < 0)
                        drain_timer = 0;
                }
            }
        }
    }
    if (health <= 0) {
        player_dead = 1;
        health = 0;
    }
    if ((last_key = key_waiting()) != 0) {
#ifdef PLAT_DOS
        shift_state = _bios_keybrd(_KEYBRD_SHIFTSTATUS);
        last_key = _bios_keybrd(_KEYBRD_READ);
#else
        shift_state = plat_shift_state();
        last_key = plat_read_key();
#endif
        if ((char)last_key == 0x13) {   /* Ctrl-S */
            sound_event(0);
            sound_on ^= 1;
            return 0;
        }
        return last_key;
    }
    return 0;
}

int wait_input(void)
{
    int k;

    while (!(k = poll_input()))
        update_mouse();
    return k;
}

#ifndef PLAT_DOS
/* Wait until no mouse button is held.  The game waits for a click by
 * waiting for the button to be down; on DOS the drawing between two such
 * waits took longer than a click lasts, but a port draws at once, and one
 * click would answer several waits (pages of text, speech bubbles). */
void wait_buttons_up(void)
{
    update_mouse();
    while (mouse_buttons & 3)
        update_mouse();
}
#endif

void wait_release(void)
{
    while (poll_input())
        ;
    last_key = 0;
#ifndef PLAT_DOS
    wait_buttons_up();
#endif
    update_mouse();
    while (!(mouse_buttons & 1) && !poll_input())
        update_mouse();
}

void update_mouse(void)
{
    if (mouse_present) {
        poll_mouse();
        if (mouse_centre) {
            mouse_x = 164;
            mouse_y = 116;
        }
        draw_cursor(0, mouse_x, mouse_y, 0, 0);
        flush_cursor();
    }
    busy = drain_timer != 0;
    update_timers();
}

int wait_menu_event(int once)
{
    int r;

    last_key = 0;
    while ((r = get_menu_event()) == -1) {
        poll_input();
        if (once && !busy)
            return -1;
    }
    return r;
}

void FAR sound_event(int n)
{
    if (!n || sound_on)
        sound_play(n);
}
