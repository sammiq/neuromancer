/* cflags: /Zi */
#include "port.h"
/* What each kind of ICE does when a program reaches it, and the status
 * readout: CS:C2BA-CF47 (hand-written assembly follows).
 * Names are provisional; the odd local names give the original frame
 * layout (MSC 5.0 orders locals by a hash of their names). */

DOS_LAYOUT_BEGIN
struct pt {i16 x, y;};
DOS_LAYOUT_END
DOS_LAYOUT_BEGIN
struct sprite {
    i16 x, y;
    i16 w, h;
};
DOS_LAYOUT_END
#define SPR(p) ((struct sprite FAR *)(p))

extern void FAR sound_event(int);
extern void close_win(void);
extern void load_anim(char *, void FAR *);
extern void load_bank(int);
extern void draw_sprite(int, int, int, char FAR *, int);
extern void flush_cursor(void);
extern void delay(int);

extern void ice_launch(void (*)(), int);
extern void ice_b683(int, int, char *);
extern void ice_say(int);
extern void cyber_draw(void);
extern void ice_ba4c(void);
int ice_c6dd(char *);
void ice_c7cf(int);
extern void win_print_new(char *, int, int);
extern unsigned char wait_release(void);
extern void open_win(int, int, int, int, int, char FAR *);
extern void show_thing(int, int, int, int, int);
#ifdef PLAT_DOS
extern int rand(void);
#endif
extern void far_strcpy(char FAR *, char FAR *);
extern void win_wipe(void);
extern void clear_regions(void);
extern void add_key_region(int, int, int, int, int);
extern int wait_menu_event(int);
#ifdef PLAT_DOS
extern int sprintf(char *, const char *, ...);
extern int strlen(char *);
extern int tolower(int);
extern int kbhit(void);
extern int getch(void);
#endif
extern void panel_blank(int);
extern i32 bios_ticks(void);
extern void draw_text(int, int, char *, char FAR *, int);
extern void show_rect_pic(int, int, int, int);
extern char *FAR date_string(int);

extern struct pt ice_path[];
extern char FAR *cyber_gfx;
extern char FAR walk_images[];
extern struct sprite FAR *ice_frames[];
extern char ice_48c8;
extern char ice_id;
extern char ice_pause;
extern char ice_48ce;
extern char ice_48d1;
extern char ice_count;
extern char ice_flag;
extern char ice_48e8;
extern char ice_48eb;
extern char ice_48c6;
extern char ice_48c7;
extern i16 ice_48c3;
extern i16 ice_48bd;
extern i16 cyber_var1;
extern i16 cyber_var3;
extern char ice_res8[];
extern char ice_res9[];
extern struct sprite FAR panel_buf;
extern unsigned char ice_uses[];
extern char ice_48e7;
extern char ice_48e6;
extern char ice_48e9;
extern char ice_48cd;
extern char ice_42dc;
extern char ice_var;
extern char cyber_auto;
extern i16 cyber_var4;
extern char ice_c633_m[];
extern char ice_c6dd_m[];
extern char frame_line[];
extern i16 link_sel;
extern i16 ice_6a06;
extern char ice_25aa[];
extern char ice_an_t[];
extern char ice_an_f1[];
extern char ice_an_t2[];
extern char ice_an_f2[];
extern char ice_an_t3[];
extern char ice_an_t4[];
extern char ice_an_f4[];
extern char ice_c9cf_m1[];
extern char ice_c9cf_m2[];
extern char cyber_hold;
extern i16 menu_lock;
extern u16 cyber_var2;
extern char ice_252b;
extern char ice_252d;
extern char ice_4afb[];
extern i16 ice_25b4;
extern char FAR ice_win[];
extern char ice_caf2_m1[];
extern char ice_caf2_m2[];
extern char ice_cbe3_m[];
extern char ice_cbe3_f[];
DOS_LAYOUT_BEGIN
struct site {char pad0; unsigned char branches;};
DOS_LAYOUT_END
extern struct site *cur_site;
extern i32 status_tick;
extern i32 drain_timer;
extern i16 no_tail;
extern i16 next_room;
extern i16 health;
extern i16 clock_minutes;
extern unsigned char clock_hours;
extern unsigned char clock_day;
extern unsigned char FAR cyber_pix[];
extern char tm_fmt0[];
extern char tm_fmt1[];
extern char tm_fmt2[];

void ice_c345(void);
void ice_c3d1(void);
void ice_c41a(void);
void ice_c4c9(void);
void ice_c858(void);
void ice_c9a9(void);
void ice_cada(void);
void ice_c2ba(char *);
void ice_cba5(void);
void ice_cc98(void);

/* A program that only works on some kinds of ICE. */
void ice_c2ba(char *p)
{
    if (!ice_c6dd(p))
        return;
    if (ice_48c8 && (*p == 0x19 && ice_id == 9 || *p == 0x1c && ice_id == 11 ||
                     ice_id == 3 && *p == 0x1b)) {
        *p = -1;
        ice_path[38].x = -1;
        ice_launch(ice_c345, 0);
        ice_b683(0, 1, (char *)ice_path);
    } else {
        ice_launch(ice_c3d1, 0);
        ice_b683(0, 1, (char *)ice_path);
    }
}

void ice_c345(void)
{
    if (ice_id == 11) {
        ice_48ce = ice_id;
        if (ice_48d1) {
            sound_event(5);
            ice_say(0x33);
        } else {
            ice_48d1++;
            cyber_var1 = (cyber_var1 >> 1) & 0x7fff;
            cyber_var3 = 1;
            cyber_draw();
            ice_say(0x32);
        }
    } else if (ice_id == 9) {
        if (!ice_count) {
            ice_flag++;
            ice_say(0x31);
        }
    } else if (ice_id == 3)
        *cyber_gfx = -2;
    close_win();
    ice_pause = 0;
}

void ice_c3d1(void)
{
    ice_pause = 0;
    close_win();
}

/* An attack program. */
void ice_c3e0(char *p)
{
    if (!ice_c6dd(p))
        return;
    ice_launch(ice_c41a, 0);
    ice_path[38].x = -1;
    ice_b683(0, 0x80, (char *)ice_path);
}

void ice_c41a(void)
{
    int dmg;

    if (!ice_48c8) {
        switch (ice_48e8) {
        case 6:
        case 11:
        case 14:
            dmg = ice_48eb;
            break;
        case 5:
        case 13:
            dmg = ice_48eb << 1;
            break;
        default:
            dmg = ice_48eb * 3;
            break;
        }
        ice_48c6++;
        ice_c7cf(dmg);
        ice_ba4c();
    }
    ice_pause = 0;
    close_win();
}

/* A program that is used up when it runs. */
void ice_c489(char *p)
{
    if (!ice_c6dd(p))
        return;
    ice_path[38].x = -1;
    *p = -1;
    ice_launch(ice_c4c9, 0);
    ice_b683(0, 0x81, (char *)ice_path);
}

void ice_c4c9(void)
{
    int i;
    char FAR *s;

    if (!ice_48c8) {
        load_anim(ice_res8, (void FAR *)walk_images);
        for (i = 0, s = walk_images; i != 16; i++) {
            ice_frames[i] = (struct sprite FAR *)s;
            s += (unsigned)SPR(s)->w * SPR(s)->h + 8;
        }
        load_bank(5);
        load_bank(7);
        for (i = 0; i != 16; i += 2) {
            draw_sprite(7, 0, 0, (char FAR *)ice_frames[i], 0);
            draw_sprite(5, 0, 0, (char FAR *)ice_frames[i + 1], 0);
            flush_cursor();
            delay(2);
        }
        load_anim(ice_res9, (void FAR *)walk_images);
        for (i = 0, s = walk_images; i != 8; i++) {
            ice_frames[i] = (struct sprite FAR *)s;
            s += (unsigned)SPR(s)->w * SPR(s)->h + 8;
        }
        load_bank(5);
        load_bank(7);
        ice_c7cf(0);
        ice_48c3 = ice_48bd;
        ice_48c7 = ice_48eb << 1;
    }
    ice_48bd = 0;
    ice_pause = 0;
    ice_48c6 = 1;
    close_win();
}

/* A program that slows the ICE down. */
void ice_c633(char *p)
{
    if (!ice_c6dd(p))
        return;
    if (ice_48c8 || !ice_48c8 && ice_uses[0]) {
        ice_pause = 0;
        win_print_new(ice_c633_m, 0, 2);
        wait_release();
        close_win();
    } else
        ice_48e9 = (0x3c >> (ice_48eb - 1)) + 2;
}

/* Leave the fight. */
void ice_c68c(void)
{
    ice_pause = 0;
    if (cyber_var4 && *cyber_gfx >= 0 && cyber_gfx[0x19] == 0x4b &&
        cyber_gfx[0x1a] == 0x47 && cyber_gfx[0x1b] == 0x42)
        return;
    if (ice_id == 11)
        return;
    cyber_auto = -1;
    if (cyber_var4)
        *cyber_gfx = -1;
}

/* Start running the program in deck slot p; whether it can run. */
int ice_c6dd(char *p)
{
    unsigned char *q;
    int n;

    ice_path[38].x = 0xa0;
    ice_path[41].x = 0xa0;
    ice_48e8 = p[0];
    ice_48e7 = p[1];
    ice_48e6 = p[2];
    open_win(6, 6, 0x11, 0x11, 5, (char FAR *)&panel_buf);
    show_thing(ice_48e8, ice_48e7, ice_48e6, 1, 0);
    if (ice_48e8 == 0x14)
        goto out;
    if (*cyber_gfx < 0 || !ice_var) {
        win_print_new(ice_c6dd_m, 0, 1);
        wait_release();
        close_win();
        return 0;
    }
    q = &ice_uses[ice_48e8 * 8 + ice_48e7];
    ice_uses[0] = 0;
    n = (*q)++;
    if (ice_48e7 - n == 0) {
        ice_uses[0]++;
        n = 1;
        (*q)--;
    } else
        n = ice_48e7 - n;
    ice_48eb = n;
out:
    ice_pause = n;
    return 1;
}

/* Roll the damage of n hits (n = 0: the program's level). */
void ice_c7cf(int n)
{
    if (n == 0)
        n = ice_48eb;
    while (n--)
        ice_48bd += (rand() & 7) + 6;
    if (ice_48cd)
        for (n = ice_42dc; n >= 0; n--)
            ice_48bd += (rand() & 3) + 2;
}

void ice_c824(char *p)
{
    if (!ice_c6dd(p))
        return;
    ice_launch(ice_c858, 0);
    ice_b683(0, 1, (char *)ice_path);
}

/* An analysis program: tell the player about the ICE, more at higher levels. */
void ice_c858(void)
{
    ice_pause = 0;
    win_print_new(ice_an_t, 0, 2);
    far_strcpy((char FAR *)frame_line, cyber_gfx + 0x19);
    win_print_new(frame_line, 1, 3);
    sprintf(frame_line, ice_an_f1, cyber_gfx[3]);
    win_print_new(frame_line, 6, 4);
    wait_release();
    if (ice_48e7 < 4)
        goto done;
    ice_c9a9();
    win_print_new(ice_an_t2, 0, 2);
    sprintf(frame_line, ice_an_f2, cyber_var1);
    win_print_new(frame_line, 0, 3);
    wait_release();
    if (ice_48e7 < 10)
        goto done;
    ice_c9a9();
    win_print_new(ice_an_t3, 0, 2);
    far_strcpy((char FAR *)frame_line, cyber_gfx + 0xd);
    win_print_new(frame_line, 0, 3);
    wait_release();
    if (ice_48e7 < 15)
        goto done;
    ice_c9a9();
    win_print_new(ice_an_t4, 0, 2);
    if (cyber_gfx[0xd] != 0x6e) {
        sprintf(frame_line, ice_an_f4, *(i16 FAR *)(cyber_gfx + 8));
        win_print_new(frame_line, 0, 3);
    }
    wait_release();
done:
    close_win();
}

void ice_c9a9(void)
{
    win_wipe();
    show_thing(ice_48e8, ice_48e7, ice_48e6, 1, 0);
}

/* A program with a choice of modes. */
void ice_c9cf(char *p)
{
    int k;

    if (!ice_c6dd(p))
        return;
    clear_regions();
    if (ice_48e7 != 1) {
        win_print_new(ice_c9cf_m1, 0, 4);
        add_key_region(3, 4, 0xe, 2, 0x32);
    }
    win_print_new(ice_c9cf_m2, 0, 2);
    add_key_region(3, 2, 0xe, 0, 0x78);
    add_key_region(3, 3, 0xe, 1, 0x31);
    if ((k = wait_menu_event(0)) == 0)
        goto none;
    ice_launch(ice_cada, 0);
    ice_6a06 = 0;
    for (k = k == 2 ? 8 : 4; k >= 0; k--)
        if (ice_25aa[k] == link_sel) {
            ice_6a06 = cyber_var1 + 0x15;
            ice_path[38].x = -1;
        }
    ice_b683(0, 1, (char *)ice_path);
    return;
none:
    ice_pause = 0;
    close_win();
}

void ice_cada(void)
{
    ice_48bd = ice_6a06;
    ice_ba4c();
    ice_pause = 0;
    close_win();
}

/* A program that toggles holding still. */
void ice_caf2(char *p)
{
    int save;

    save = *cyber_gfx;
    *cyber_gfx = 0;
    if (!ice_c6dd(p)) {
        *cyber_gfx = save;
        ice_pause = 0;
        return;
    }
    *cyber_gfx = save;
    ice_pause = 0;
    if ((cyber_hold ^= 1) != 0)
        win_print_new(ice_caf2_m1, 3, 2);
    else
        win_print_new(ice_caf2_m2, 3, 2);
    wait_release();
    close_win();
}

/* A program that slows the ICE's animation. */
void ice_cb6b(char *p)
{
    if (!ice_c6dd(p))
        return;
    ice_launch(ice_cba5, 0);
    ice_path[38].x = -1;
    ice_b683(0, 0x80, (char *)ice_path);
}

void ice_cba5(void)
{
    ice_48c6++;
    ice_pause = 0;
    close_win();
    if (ice_48e8 == 0x17)
        ice_252b = ice_48eb + 1;
    else
        ice_252d = ice_48eb << 5;
}

void ice_cbd3(char *p)
{
    ice_c2ba(p);
}

/* Show how many branches the current site has. */
void ice_cbe3(void)
{
    if (menu_lock) {
        open_win(6, 10, 0x14, 0x15, 1, ice_win);
        win_print_new(ice_cbe3_m, 5, 0);
        delay(0x26);
        win_wipe();
        sprintf(frame_line, ice_cbe3_f, cur_site->branches);
        win_print_new(frame_line, 0, 0);
        wait_release();
        close_win();
    }
}

void ice_cc5d(void)
{
}

/* A program that drains the player's shields... to refill them. */
void ice_cc5e(char *p)
{
    if (!ice_c6dd(p))
        return;
    ice_launch(ice_cc98, 0);
    ice_path[38].x = -1;
    ice_b683(0, 0x81, ice_4afb);
}

void ice_cc98(void)
{
    sound_event(13);
    cyber_var2 = 0;
    ice_pause = 0;
    cyber_var3 = 1;
    cyber_draw();
    close_win();
}

/* Normalise the far pointer at p: carry the offset (p[0]) above its low
 * nibble into the segment (p[1]), so the pointer can move nearly 64 KB on
 * without wrapping.  Nothing to do where memory is flat. */
void carry_nibble(unsigned *p)
{
#ifdef PLAT_DOS
    p[1] += p[0] >> 4;
    p[0] &= 0xf;
#else
    (void)p;
#endif
}

/* Whether pat occurs in s, ignoring case. */
int str_match(char *s, char *pat)
{
    register char *ps;
    register char *pp;
    int np;
    int n;

    np = strlen(pat);
    n = strlen(s);
    if (n >= np)
        for (n = n - np + 1; n != 0; n--, s++) {
            for (ps = s, pp = pat; tolower(*ps) == tolower(*pp) && *pp; ps++, pp++)
                ;
            if (*pp == 0)
                return 1;
        }
    return 0;
}

/* A digit typed at the keyboard, or -1. */
int key_digit(void)
{
    if (kbhit())
        return getch() - '0';
    return -1;
}

void stub_cd80(void)
{
}

void blank_panel(void)
{
    panel_blank(1);
}

void cyber_setup(int v)
{
    ice_25b4 = v;
}

/* Redraw the status readout when the clock has ticked. */
void update_timers(void)
{
    char buf[32];

    if (ice_25b4 == -1)
        return;
    if (bios_ticks() == status_tick)
        return;
    if (!no_tail && (next_room == 0x31 || next_room == 0x15))
        ice_25b4 = 1;
    if (ice_25b4 == 0) {
        sprintf(buf, tm_fmt0, drain_timer);
        if (!no_tail) {
            draw_text(0x60, 0x95, buf, (char FAR *)cyber_pix, 0xa0);
            show_rect_pic(0x60, 0x95, 0x9f, 0x9c);
        } else {
            draw_text(0x98, 0x40, buf, (char FAR *)cyber_pix, 0xa0);
            show_rect_pic(0x98, 0xb8, 0xd7, 0xbf);
        }
        status_tick = bios_ticks();
        return;
    } else if (ice_25b4 == 1) {
        sprintf(buf, tm_fmt1, health);
        draw_text(0x60, 0x95, buf, (char FAR *)cyber_pix, 0xa0);
    } else if (ice_25b4 == 2) {
        sprintf(buf, tm_fmt2, clock_hours, clock_minutes);
        draw_text(0x60, 0x95, buf, (char FAR *)cyber_pix, 0xa0);
    } else if (ice_25b4 == 3)
        draw_text(0x60, 0x95, date_string(clock_day), (char FAR *)cyber_pix, 0xa0);
    show_rect_pic(0x60, 0x95, 0x9f, 0x9c);
    status_tick = bios_ticks();
}

void stub_cf47(void)
{
}
