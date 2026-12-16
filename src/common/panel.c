/* cflags: /Zi */
#include "port.h"
/* Screen panels (full screen, speech/thought bubbles, picture and text
 * boxes): CS:47EE-58C2.  The end is a guess: 58C2 is the first even
 * function start after it, and what follows is a different subsystem.
 * Names are provisional, chosen from how the values are used. */

DOS_LAYOUT_BEGIN
struct sprite {
    i16 x, y;
    i16 w, h;
};
DOS_LAYOUT_END

DOS_LAYOUT_BEGIN
struct region {
    i16 x0, y0, x1, y1;
    i16 value;
    i16 key;
};
DOS_LAYOUT_END

struct panel {
    int x0, y0, x1, y1;         /* in pixels */
    int type;
    int nlines;
    int cx, cy;                 /* text cursor */
    int nregions;
    struct region *regions[10];
    int stride;                 /* bytes per line of the panel's buffer */
};

#ifdef PLAT_DOS
extern struct panel panel;              /* the open panel */
extern struct panel panel_stack[3];     /* panels it covers, [0] last */
#else
struct panel panel;                     /* native: they hold pointers */
struct panel panel_stack[3];
#endif
extern i16 win_layer;
extern i16 player_x;
extern i16 no_tail;
extern struct sprite FAR full_screen;
extern struct sprite FAR win_default_buf;
extern struct sprite FAR panel_buf;
/* bubble tails, by bubble type and which side of the player */
extern struct sprite FAR say_tail_right;
extern struct sprite FAR say_tail_left;
extern struct sprite FAR think_tail_right;
extern struct sprite FAR think_tail_left;

extern void draw_sprite();
extern void place_sprite();
extern void flush_cursor(void);
void bad_window(void);
int mouse_in_region(struct region *);
int pick_region(struct region *, char FAR *);
void flash_region(struct region *, char FAR *);
void room_click(void);
extern void delay(int);
extern void free_layer(int);
#ifdef PLAT_DOS
extern int toupper(int);
#endif
extern i16 mouse_x;
extern i16 player_y;
extern i16 walk_dir;
extern i16 shift_state;
extern i16 mouse_present;
extern char FAR *text_font;     /* the font draw_text uses */
extern char FAR *saved_font;
extern char FAR *wide_font;
extern struct sprite FAR cursor_sprite;
extern i16 mouse_y;
extern char bad_window_msg[];
extern struct region screen_regions[10];
#ifdef PLAT_DOS
extern int printf();
#endif
extern void quit_game(void);
extern int inv_check(void);
extern void draw_frame(int, int, int, int, char FAR *, unsigned);
extern void file_read(int, void FAR *, unsigned);
extern void file_write(int, void FAR *, unsigned);
extern unsigned char mouse_buttons;
void panel_frame(void);
void panel_full_screen(void);
void panel_scroll(void);
void panel_blank(int);
void panel_show(void);
extern void wait_release(void);
extern int poll_input(void);
extern void update_mouse(void);
extern i16 scroll_speed;
void pad_line(char *, int);
extern void FAR wrap_start(char *, char *, int);
extern int FAR wrap_next(void);
void wide_begin(void);
void wide_end(void);
extern void draw_text(int, int, char *, char FAR *, int);
extern void scroll_up(struct sprite FAR *, int, int, int, int, int);
extern void show_rect(int, int, int, int, int);
extern void show_rect_pic(int, int, int, int);

void open_window(int type, int nlines)
{
    char tmp[44];
    struct sprite FAR *spr;

    panel_stack[2] = panel_stack[1];
    panel_stack[1] = panel_stack[0];
    panel_stack[0] = panel;
    panel.type = type;
    panel.nregions = 0;
    switch (type) {
    case 0:
        panel_full_screen();
        panel.x0 = panel.y0 = 0;
        panel.x1 = 319;
        panel.y1 = 199;
        panel.stride = 160;
        draw_sprite(10, 0, 0, &full_screen, 1);
        flush_cursor();
        break;
    case 1:
    case 5:
    case 8:
        panel.x0 = 0;
        panel.y0 = 4;
        panel.x1 = 319;
        panel.y1 = nlines * 8 + 19;
        panel.nlines = nlines;
        panel.stride = 160;
        if (!no_tail) {
            if (panel.type == 1) {
                if (player_x < 160)
                    place_sprite(3, player_x + 8, panel.y1 + 1, &say_tail_right, 0);
                else
                    place_sprite(3, player_x - 8, panel.y1 + 1, &say_tail_left, 0);
            } else {
                if (player_x < 160)
                    place_sprite(3, player_x + 8, panel.y1 + 1, &think_tail_right, 0);
                else
                    place_sprite(3, player_x - 8, panel.y1 + 1, &think_tail_left, 0);
            }
        }
        panel_frame();
        break;
    case 2:
        panel.x0 = 0;
        panel.y0 = 4;
        panel.x1 = 319;
        panel.y1 = 107;
        panel.cx = 8;
        panel.cy = 8;
        panel.stride = 160;
        spr = &win_default_buf;
        spr->x = 0;
        spr->y = 0;
        spr->w = 160;
        spr->h = 104;
        panel_frame();
        panel_blank(0);
        place_sprite(win_layer--, 0, panel.y0, &win_default_buf, 1);
        flush_cursor();
        break;
    case 3:
        panel.x0 = 56;
        panel.y0 = 128;
        panel.x1 = 231;
        panel.y1 = 191;
        panel.stride = 88;
        panel_frame();
        panel_blank(0);
        spr = &panel_buf;
        spr->x = 0;
        spr->y = 0;
        spr->w = 88;
        spr->h = 64;
        place_sprite(win_layer--, panel.x0, panel.y0, &panel_buf, 1);
        flush_cursor();
        break;
    case 4:
        panel.x0 = 32;
        panel.y0 = 128;
        panel.x1 = 271;
        panel.y1 = 191;
        panel.stride = 120;
        spr = &win_default_buf;
        spr->x = 0;
        spr->y = 0;
        spr->w = 120;
        spr->h = 64;
        panel_frame();
        panel_blank(0);
        place_sprite(win_layer--, panel.x0, panel.y0, &win_default_buf, 1);
        flush_cursor();
        break;
    default:
        bad_window();
    }
}

void panel_reset_regions(void)
{
    switch (panel.type) {
    case 0:
    case 2:
    case 3:
    case 4:
        break;
    default:
        bad_window();
    }
    panel.nregions = 0;
}

void panel_add_region(struct region *r)
{
    switch (panel.type) {
    case 0:
    case 2:
    case 3:
        panel.regions[panel.nregions++] = r;
        break;
    case 4:
        panel.regions[panel.nregions++] = r;
        r->x0 = r->x0 * 8 + panel.x0 + 8;
        r->y0 = r->y0 * 8 + panel.y0 + 8;
        r->x1 = r->x1 * 8 + r->x0 - 1;
        r->y1 = r->y0 + 7;
        break;
    default:
        bad_window();
    }
}

void panel_set_cursor(int x, int y)
{
    switch (panel.type) {
    case 2:
    case 3:
        panel.cx = x;
        panel.cy = y;
        break;
    default:
        bad_window();
    }
}

/* Draw text in the open panel.  Depending on the panel this is a block of
 * prepared 39-byte lines, word-wrapped text that scrolls (waiting for the
 * player every screenful), or one line at x, y. */
void draw_lines(char *text, int x, int y, int mode)
{
    union {
        char line[20];
        struct sprite FAR *spr;
    } u;
    int i;
    int k;
    char lines[40];

    switch (panel.type) {
    case 0:
        wrap_start(text, u.line, 17);
        i = 0;
        while (wrap_next()) {
            pad_line(u.line, 17);
            panel_scroll();
            draw_text(176, 182, u.line, (char FAR *)(&full_screen + 1), panel.stride);
            show_rect_pic(176, 134, 311, 189);
            if (++i == 7 && *text) {
                wait_release();
                i = 0;
            }
        }
        break;
    case 5:
        if (mode == 0) {
            k = panel.nlines;
            for (i = 0; i != k; i++) {
                draw_text(8, i * 8 + 8, text, (char FAR *)(&win_default_buf + 1), panel.stride);
                text += 39;
            }
            u.spr = &win_default_buf;
            u.spr->x = 0;
            u.spr->y = 0;
            u.spr->w = 160;
            u.spr->h = panel.nlines * 8 + 16;
            place_sprite(win_layer--, 0, panel.y0, &win_default_buf, 1);
            flush_cursor();
        } else {
            x = x * 8 + 8;
            y = y * 8 + 8;
            draw_text(x, y, text, (char FAR *)(&win_default_buf + 1), panel.stride);
            show_rect_pic(x + panel.x0, y + panel.y0, panel.x1, y + panel.y0 + 8);
        }
        break;
    case 1:
    case 8:
        i = panel.nlines;
        for (k = 0; k != i; k++) {
            draw_text(8, k * 8 + 8, text, (char FAR *)(&win_default_buf + 1), panel.stride);
            text += 39;
        }
        u.spr = &win_default_buf;
        u.spr->x = 0;
        u.spr->y = 0;
        u.spr->w = 160;
        u.spr->h = panel.nlines * 8 + 16;
        place_sprite(win_layer--, 0, panel.y0, &win_default_buf, 1);
        flush_cursor();
        break;
    case 2:
        if (x) {
            wrap_start(text, lines, 38);
            for (k = panel.cy; wrap_next(); k += 8) {
                if (x == 1)
                    pad_line(lines, 38);
                draw_text(panel.cx, k, lines, (char FAR *)(&win_default_buf + 1), panel.stride);
            }
            show_rect(2, panel.x0, panel.y0 + panel.cy, panel.x1, k + panel.y0);
        } else {
            wide_begin();
            wrap_start(text, lines, 38);
            k = 0;
            while (wrap_next()) {
                pad_line(lines, 38);
                panel_scroll();
                draw_text(8, 88, lines, (char FAR *)(&win_default_buf + 1), panel.stride);
                show_rect(2, panel.x0, panel.y0 + 16, panel.x1, panel.y1 - 8);
                if (++k == 9 && *text) {
                    wait_release();
                    k = 0;
                }
            }
            if (k)
                wait_release();
            wide_end();
        }
        break;
    case 3:
        draw_text(x, y, text, (char FAR *)(&panel_buf + 1), panel.stride);
        show_rect(2, x + panel.x0, y + panel.y0, panel.x1, y + panel.y0 + 8);
        break;
    case 4:
        x = x * 8 + 8;
        y = y * 8 + 8;
        draw_text(x, y, text, (char FAR *)(&win_default_buf + 1), panel.stride);
        show_rect(2, x + panel.x0, y + panel.y0, panel.x1, y + panel.y0 + 8);
        break;
    default:
        bad_window();
    }
}

/* Draw one character at x, y in the open panel. */
void panel_putc(int x, int y, char c)
{
    char str[2];
    int py;
    int px;

    str[0] = c;
    str[1] = 0;
    px = x + panel.x0;
    py = y + panel.y0;
    switch (panel.type) {
    case 2:
        draw_text(x, y, str, (char FAR *)(&win_default_buf + 1), panel.stride);
        show_rect(2, px, py, px + 8, py + 8);
        break;
    default:
        bad_window();
    }
}

/* Scroll the panel's text up one line, at the speed the player picks
 * with the < and > keys. */
void panel_scroll(void)
{
    int ey;
    int rgt;
    int sy;
    int left;
    int k;
    int count;
    int i;

    switch (panel.type) {
    case 0:
        left = 176;
        sy = 134;
        rgt = 311;
        ey = 189;
        break;
    case 2:
        left = 8;
        sy = panel.y0 + 16;
        rgt = 311;
        ey = panel.y1 - 8;
        break;
    default:
        bad_window();
    }
    count = 8 / scroll_speed;
    for (i = 0; i != count; i++) {
        update_mouse();
        if (panel.type == 0) {
            scroll_up(&full_screen, left, sy, rgt, ey, scroll_speed);
            show_rect_pic(left, sy, rgt, ey);
        } else {
            scroll_up(&win_default_buf, left, 16, rgt, ey - sy + 16, scroll_speed);
            show_rect(2, left, sy, rgt, ey);
        }
    }
    if ((k = (unsigned char)poll_input()) == '>')
        scroll_speed <<= 1;
    else if (k == '<')
        scroll_speed >>= 1;
    if (scroll_speed < 1)
        scroll_speed = 1;
    if (scroll_speed > 8)
        scroll_speed = 8;
}

/* Fill the panel's text area with colour 15, and show it if asked. */
void panel_blank(int show)
{
    int rows;
    int j;
    char fill;
    int w;
    char FAR *ptr;
    int pad;

    switch (panel.type) {
    case 0:
        ptr = (char FAR *)(&full_screen + 1) + 134 * 160 + 87;
        fill = 0xff;
        w = 70;
        rows = 60;
        pad = 90;
        break;
    case 2:
        ptr = (char FAR *)(&win_default_buf + 1) + 8 * 160 + 4;
        fill = 0xff;
        w = 152;
        rows = 88;
        pad = 8;
        break;
    case 3:
        ptr = (char FAR *)(&panel_buf + 1) + 8 * 88 + 4;
        fill = 0xff;
        w = 80;
        rows = 48;
        pad = 8;
        break;
    case 4:
        ptr = (char FAR *)(&win_default_buf + 1) + 8 * 120 + 4;
        fill = 0xff;
        w = 112;
        rows = 48;
        pad = 8;
        break;
    default:
        bad_window();
    }
    for (; rows; rows--) {
        for (j = w; j; j--)
            *ptr++ = fill;
        ptr += pad;
    }
    if (show)
        panel_show();
}

/* Copy the panel's area to the screen. */
void panel_show(void)
{
    switch (panel.type) {
    case 0:
        show_rect_pic(174, 134, 313, 193);
        break;
    case 2:
    case 3:
    case 4:
        show_rect(2, panel.x0, panel.y0, panel.x1, panel.y1);
        break;
    default:
        bad_window();
    }
}

/* Find the panel region the player chose: by its key when mode is 1
 * (flashing it three times), otherwise by the mouse.  -1 if none. */
int key_event(int mode, int key)
{
    register struct region *reg;
    int j;
    int i;
    char FAR *spr;

    switch (panel.type) {
    case 0:
        if (mode == 0 && mouse_y < 128) {
            room_click();
            return -1;
        }
        spr = (char FAR *)&full_screen;
        break;
    case 2:
    case 4:
        spr = (char FAR *)&win_default_buf;
        break;
    case 3:
        spr = (char FAR *)&panel_buf;
        break;
    default:
        bad_window();
    }
    if (mode == 1) {
        key = toupper(key);
        for (i = 0; i != panel.nregions; i++) {
            if (toupper(panel.regions[i]->key) == key) {
                for (j = 0; j != 3; j++) {
                    flash_region(panel.regions[i], spr);
                    delay(1);
                    flash_region(panel.regions[i], spr);
                    delay(1);
                }
                return panel.regions[i]->value;
            }
        }
    } else {
        for (i = 0; i != panel.nregions; i++) {
            reg = panel.regions[i];
            if (mouse_in_region(reg))
                return pick_region(reg, spr);
        }
    }
    return -1;
}

void close_window(void)
{
    switch (panel.type) {
    case 0:
        break;
    case 1:
    case 5:
    case 8:
        free_layer(3);
    case 2:
    case 3:
    case 4:
        free_layer(++win_layer);
        flush_cursor();
        break;
    default:
        bad_window();
    }
    panel = panel_stack[0];
    panel_stack[0] = panel_stack[1];
    panel_stack[1] = panel_stack[2];
}

/* Light a region while the button is held and the mouse is over it;
 * its value if the button is let go there, otherwise -1. */
int pick_region(register struct region *r, char FAR *buf)
{
    int lit;

    lit = 1;
    flash_region(r, buf);
    while (mouse_buttons & 1) {
        if (mouse_in_region(r)) {
            if (lit == 0) {
                flash_region(r, buf);
                lit = 1;
            }
        } else if (lit == 1) {
            flash_region(r, buf);
            lit = 0;
        }
        update_mouse();
    }
    if (lit == 1) {
        flash_region(r, buf);
        return r->value;
    } else
        return -1;
}

/* Invert a region of the panel's buffer and show it. */
void flash_region(struct region *r, char FAR *buf)
{
    unsigned char rmask;
    int y1;
    int nbytes;
    register int w;            /* bytes per line */
    unsigned char lft;
    int top;
    unsigned char FAR *p;
    register int nr;            /* lines */
    int mod;                    /* bytes from the end of one line to the next */

    top = r->y0 - panel.y0;
    y1 = r->y1 - panel.y0;
    p = buf + top * panel.stride + ((r->x0 - panel.x0) >> 1) + 8;
    nr = y1 - top + 1;
    w = ((r->x1 | 1) - (r->x0 & 0xfffe) + 1) >> 1;
    mod = panel.stride - w;
    lft = (r->x0 & 1) ? 0x0f : 0xff;
    rmask = (r->x1 & 1) ? 0xff : 0xf0;
    if (w == 1)
        rmask &= lft;
    nbytes = w;
    while (nr--) {
        if (--w != 0) {
            *p++ = *p ^ lft;
            while (--w != 0)
                *p++ = *p ^ 0xff;
        }
        *p++ = *p ^ rmask;
        p += mod;
        w = nbytes;
    }
    show_rect_pic(r->x0, r->y0, r->x1, r->y1);
}

/* Draw the open panel's frame into its buffer. */
void panel_frame(void)
{
    char rect[8];
    struct sprite FAR *spr;
    char big[42];

    if (panel.type == 3)
        spr = &panel_buf;
    else
        spr = &win_default_buf;
    switch (panel.type) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 8:
        draw_frame(panel.x0, panel.y0, panel.x1, panel.y1,
                   (char FAR *)(spr + 1), panel.stride);
        break;
    default:
        bad_window();
    }
}

/* Pad the string with spaces to n characters. */
void pad_line(char *s, int n)
{
    int i;

    for (i = 0; *s; s++, i++)
        ;
    *s = ' ';
    for (; i < n; i++)
        *s++ = ' ';
    *s = 0;
}

void bad_window(void)
{
    printf(bad_window_msg);
    wait_release();
    quit_game();
}

int mouse_in_region(struct region *r)
{
    if (r->x0 <= mouse_x && r->x1 >= mouse_x && r->y0 <= mouse_y && r->y1 >= mouse_y)
        return 1;
    return 0;
}

/* The full-screen panel's regions. */
void panel_full_screen(void)
{
    panel_reset_regions();
    panel_add_region(&screen_regions[0]);
    panel_add_region(&screen_regions[2]);
    if (inv_check())
        panel_add_region(&screen_regions[1]);
    panel_add_region(&screen_regions[3]);
    panel_add_region(&screen_regions[4]);
    panel_add_region(&screen_regions[5]);
    panel_add_region(&screen_regions[6]);
    panel_add_region(&screen_regions[7]);
    panel_add_region(&screen_regions[8]);
    panel_add_region(&screen_regions[9]);
}

/* Flash the panel's first region three times. */
void flash_first_region(void)
{
    int i;

    for (i = 0; i != 3; i++) {
        flash_region(panel.regions[0], (char FAR *)&full_screen);
        delay(1);
        flash_region(panel.regions[0], (char FAR *)&full_screen);
        delay(1);
    }
}

void save_panels(int fd)
{
    file_write(fd, (void FAR *)panel_stack, sizeof panel_stack);
    file_write(fd, (void FAR *)&panel, sizeof panel);
}

void load_panels(int fd)
{
    file_read(fd, (void FAR *)panel_stack, sizeof panel_stack);
    file_read(fd, (void FAR *)&panel, sizeof panel);
}

/* A click in the room on the full-screen panel: walk towards it. */
void room_click(void)
{
    int d;

    d = player_x - mouse_x;
    if (d > 12 || d < -12)
        walk_dir = (d > 0) ? 3 : 1;
    else {
        d = player_y - mouse_y;
        if (d > 2 || d < -2)
            walk_dir = (player_y > mouse_y) ? 0 : 2;
    }
    shift_state = 0;
}

/* Switch to the wide font, hiding the mouse pointer. */
void wide_begin(void)
{
    if (mouse_present) {
        free_layer(0);
        flush_cursor();
    }
    saved_font = text_font;
    text_font = wide_font;
}

void wide_end(void)
{
    text_font = saved_font;
    if (mouse_present) {
        place_sprite(0, mouse_x, mouse_y, &cursor_sprite, 0);
        flush_cursor();
    }
}
