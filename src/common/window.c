/* cflags: /Zi */
#include "port.h"
/* Window stack, text printing and line input: CS:3A9E-...
 * The ends of this original source file are not known yet.
 * Names are provisional, chosen from how the values are used. */

#include <string.h>

DOS_LAYOUT_BEGIN
struct sprite {
    i16 x, y;
    i16 w, h;
};
DOS_LAYOUT_END

struct rect {
    int x0, y0, x1, y1;
};

DOS_LAYOUT_BEGIN
struct region {
    i16 x0, y0, x1, y1;         /* clickable area, in pixels */
    i16 value;                  /* returned when chosen */
    i16 key;                    /* shortcut key */
};
DOS_LAYOUT_END

struct window {
    struct rect outer;          /* frame, in pixels */
    struct rect inner;          /* text area, in pixels */
    struct rect clip;
    int type;                   /* 6 text window, 7 picture */
    int nregions;
    struct region regions[16];
    int stride;                 /* bytes per line of buf */
    struct sprite FAR *buf;     /* header, then the window's pixels */
};

#ifdef PLAT_DOS
extern struct window windows[4];        /* [0] is the top window */
#else
struct window windows[4];               /* native: it holds pointers */
#endif
extern i16 win_layer;
extern i16 win_lines;           /* lines printed since the window was cleared */
extern i16 scroll_speed;
extern struct sprite FAR win_default_buf;

extern void place_sprite(int, int, int, struct sprite FAR *, int);
extern void flush_cursor(void);
extern void bad_window(void);
extern void wait_release(void);
extern void update_mouse(void);
extern int poll_input(void);
extern void pad_line(char *, int);
extern void FAR wrap_start(char *, char *, int);
extern int FAR wrap_next(void);
extern void wide_begin(void);
extern void wide_end(void);
extern void scroll_up(struct sprite FAR *, int, int, int, int, int);
extern void show_rect(int, int, int, int, int);
extern void show_rect_pic(int, int, int, int);
extern void draw_text(int, int, char *, char FAR *, int);
extern int is_text_char(int);
#ifdef PLAT_DOS
extern int toupper(int);
#endif
extern void delay(int);
extern unsigned char mouse_buttons;
extern int mouse_in_region(struct region *);
extern char mouse_centre;
extern char FAR screen_save[];
extern void draw_sprite(int, int, int, struct sprite FAR *);
extern void free_layer(int);
extern void show_layer(int);
extern char frame_line[];
extern unsigned char frame_corner[4][32];
/* One-character strings for the window sides; in CONST, referenced at
 * their original addresses until whole files are linked. */
extern char frame_left[], frame_right[];
extern void file_read(int, void FAR *, unsigned);
extern void file_write(int, void FAR *, unsigned);

void win_draw_frame(void);
void win_wipe(void);
void win_refresh(void);
void win_print(char *text, int x, int y, int reset);
void invert_region(struct region *r, char FAR *buf);
void draw_frame(int x0, int y0, int x1, int y1, char FAR *buf, unsigned stride);
int track_region(struct region *r, char FAR *buf);

void open_win(int type, int x, int y, int w, int h, struct sprite FAR *buf)
{
    struct sprite FAR *p;

    windows[3] = windows[2];
    windows[2] = windows[1];
    windows[1] = windows[0];
    switch (windows[0].type = type) {
    case 6:
        if (!buf)
            p = &win_default_buf;
        else
            p = buf;
        break;
    case 7:
        windows[0].outer.x0 = x;
        windows[0].outer.y0 = y;
        windows[0].outer.x1 = x + w - 1;
        windows[0].outer.y1 = y + h - 1;
        windows[0].inner = windows[0].outer;
        windows[0].clip = windows[0].outer;
        windows[0].nregions = 0;
        windows[0].buf = buf;
        windows[0].stride = 160;
        place_sprite(10, x, y, buf, 1);
        flush_cursor();
        return;
    default:
        bad_window();
    }
    windows[0].inner.x0 = x * 8;
    windows[0].inner.y0 = y * 8;
    windows[0].inner.x1 = w * 8 + windows[0].inner.x0 - 1;
    windows[0].inner.y1 = h * 8 + windows[0].inner.y0 - 1;
    windows[0].clip = windows[0].inner;
    windows[0].outer.x0 = windows[0].inner.x0 - 8;
    windows[0].outer.y0 = windows[0].inner.y0 - 8;
    windows[0].outer.x1 = windows[0].inner.x1 + 8;
    windows[0].outer.y1 = windows[0].inner.y1 + 8;
    windows[0].nregions = 0;
    windows[0].buf = p;
    windows[0].stride = w * 4 + 8;
    p->x = 0;
    p->y = 0;
    p->w = w * 4 + 8;
    p->h = h * 8 + 16;
    if (type != 7)
        place_sprite(win_layer--, windows[0].outer.x0, windows[0].outer.y0, p, 1);
    win_draw_frame();
    win_wipe();
}

void win_print_at(char *text, int x, int y)
{
    win_print(text, x, y, 0);
}

void win_print_new(char *text, int x, int y)
{
    win_print(text, x, y, 1);
}

/* Print word-wrapped text at x, y (character cells in a text window,
 * pixels in a picture window), scrolling when the window is full. */
void win_print(char *text, int x, int y, int reset)
{
    int cols;
    char line[42];
    int y0;
    int rows;
    int n;

    switch (windows[0].type) {
    case 6:
        x = x * 8 + windows[0].inner.x0;
        y = y * 8 + windows[0].inner.y0;
        break;
    case 7:
        break;
    default:
        bad_window();
    }
    y0 = y;
    cols = (windows[0].clip.x1 - x + 1) / 8;
    if (cols == 40)
        wide_begin();
    rows = (windows[0].clip.y1 - windows[0].clip.y0 + 1) / 8;
    win_lines = reset ? 0 : win_lines;
    wrap_start(text, line, cols);
    wrap_next();
    do {
        if (win_lines % rows == 0 && win_lines != 0)
            wait_release();
        if (rows > win_lines && y != windows[0].inner.y1 + 1)
            ;
        else {
            update_mouse();
            n = (unsigned char)poll_input();
            if (n == '>')
                scroll_speed <<= 1;
            else if (n == '<')
                scroll_speed >>= 1;
            if (scroll_speed < 1)
                scroll_speed = 1;
            if (scroll_speed > 8)
                scroll_speed = 8;
            for (n = 8 / scroll_speed; n != 0; n--) {
                scroll_up(windows[0].buf,
                          windows[0].clip.x0 - windows[0].outer.x0,
                          windows[0].clip.y0 - windows[0].outer.y0,
                          windows[0].clip.x1 - windows[0].outer.x0,
                          windows[0].clip.y1 - windows[0].outer.y0,
                          scroll_speed);
                if (windows[0].type != 7)
                    show_rect(2, windows[0].clip.x0, windows[0].clip.y0,
                              windows[0].clip.x1, windows[0].clip.y1);
                else
                    show_rect_pic(windows[0].clip.x0, windows[0].clip.y0,
                                  windows[0].clip.x1, windows[0].clip.y1);
            }
            y -= 8;
            pad_line(line, cols);
            y0 = windows[0].clip.y0;
        }
        draw_text(x - windows[0].outer.x0, y - windows[0].outer.y0, line,
                  (char FAR *)(windows[0].buf + 1), windows[0].stride);
        if (windows[0].type != 7)
            show_rect(2, x, y0, windows[0].inner.x1, y + 7);
        else
            show_rect_pic(x, y0, windows[0].inner.x1, y + 7);
        y += 8;
        win_lines++;
    } while (wrap_next());
    if (cols == 40)
        wide_end();
}

void win_putc(char c, int x, int y)
{
    char s[2];

    s[0] = c;
    s[1] = 0;
    win_print(s, x, y, 1);
}

void win_draw_frame(void)
{
    char unused[50];

    switch (windows[0].type) {
    case 6:
        draw_frame(windows[0].outer.x0, windows[0].outer.y0,
                   windows[0].outer.x1, windows[0].outer.y1,
                   (char FAR *)(windows[0].buf + 1), windows[0].stride);
        break;
    default:
        bad_window();
    }
}

/* Fill the text area with colour 0xff. */
void win_wipe(void)
{
    char FAR *p;
    register int cols;
    register int rows;
    int i;

    switch (windows[0].type) {
    case 6:
        rows = windows[0].inner.y1 - windows[0].inner.y0 + 1;
        cols = (windows[0].inner.x1 - windows[0].inner.x0 + 1) / 2;
        p = (char FAR *)windows[0].buf + windows[0].stride * 8 + 12;
        break;
    default:
        bad_window();
    }
    for (; rows != 0; rows--) {
        for (i = cols; i != 0; i--)
            *p++ = 0xff;
        p += 8;
    }
    win_refresh();
}

void win_blank_line(int y)
{
    char line[42];
    int i;

    i = (windows[0].inner.x1 - windows[0].inner.x0 + 1) / 8;
    line[i--] = 0;
    while (i != -1)
        line[i--] = ' ';
    win_print_new(line, 0, y);
}

void win_refresh(void)
{
    switch (windows[0].type) {
    case 6:
    case 7:
        show_rect_pic(windows[0].outer.x0, windows[0].outer.y0,
                      windows[0].outer.x1, windows[0].outer.y1);
        break;
    default:
        bad_window();
    }
}

/* Let the player type up to max characters at x, y; '<' is the cursor.
 * Returns -1 if Esc was pressed. */
int input_line(char *buf, int x, int y, int max)
{
    char tmp[10];
    int cnt;
    int key;

    memset(buf, ' ', max + 1);
    buf[max + 1] = 0;
    buf[0] = '<';
    cnt = 0;
    do {
        win_print_new(buf, x, y);
        update_mouse();
        if (key = poll_input()) {
            key &= 0xff;
            if (key == 0x1b)
                return -1;
            if (is_text_char(key) || key == ' ') {
                if (cnt != max) {
                    buf[cnt++] = key;
                    buf[cnt] = '<';
                }
            } else if (key == 8 && cnt != 0) {
                buf[cnt] = ' ';
                cnt--;
                buf[cnt] = '<';
            }
        }
    } while (key != '\r');
    buf[cnt] = 0;
    return 0;
}

void win_add_region(struct region r)
{
    switch (windows[0].type) {
    case 7:
        windows[0].regions[windows[0].nregions++] = r;
        break;
    case 6:
        r.x0 = r.x0 * 8 + windows[0].inner.x0;
        r.y0 = r.y0 * 8 + windows[0].inner.y0;
        r.x1 = r.x1 * 8 + r.x0 - 1;
        r.y1 = r.y0 + 7;
        windows[0].regions[windows[0].nregions++] = r;
        break;
    default:
        bad_window();
    }
}

/* Find the menu entry for a key (mode 1) or under the mouse (mode 0),
 * flash or track it, and return its value; -1 if there is none. */
int menu_key_event(int mode, int key)
{
    int i;
    int j;

    switch (windows[0].type) {
    case 6:
    case 7:
        break;
    default:
        bad_window();
    }
    if (mode == 1) {
        key = toupper(key);
        for (i = 0; i != windows[0].nregions; i++) {
            if (toupper(windows[0].regions[i].key) == key) {
                for (j = 0; j != 3; j++) {
                    invert_region(&windows[0].regions[i], (char FAR *)windows[0].buf);
                    delay(1);
                    invert_region(&windows[0].regions[i], (char FAR *)windows[0].buf);
                    delay(1);
                }
                return windows[0].regions[i].value;
            }
        }
    } else {
        for (i = 0; i != windows[0].nregions; i++)
            if (mouse_in_region(&windows[0].regions[i]))
                return track_region(&windows[0].regions[i], (char FAR *)windows[0].buf);
    }
    return -1;
}

void clear_regions(void)
{
    windows[0].nregions = 0;
}

/* Highlight a menu entry while the button is held over it; returns its
 * value if the button is released over it, else -1. */
int track_region(register struct region *r, char FAR *buf)
{
    int lit;

    lit = 1;
    invert_region(r, buf);
    while (mouse_buttons & 1) {
        if (mouse_in_region(r)) {
            if (lit == 0) {
                invert_region(r, buf);
                lit = 1;
            }
        } else if (lit == 1) {
            invert_region(r, buf);
            lit = 0;
        }
        update_mouse();
    }
    if (lit == 1) {
        invert_region(r, buf);
        return r->value;
    } else
        return -1;
}

/* Invert the pixels of a menu entry (4-bit pixels, two per byte). */
void invert_region(struct region *r, char FAR *buf)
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

    top = r->y0 - windows[0].outer.y0;
    y1 = r->y1 - windows[0].outer.y0;
    p = buf + top * windows[0].stride + ((r->x0 - windows[0].outer.x0) >> 1) + 8;
    nr = y1 - top + 1;
    w = ((r->x1 | 1) - (r->x0 & 0xfffe) + 1) >> 1;
    mod = windows[0].stride - w;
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

void win_set_clip(int x, int y, int w, int h)
{
    windows[0].clip.x0 = x * 8 + windows[0].inner.x0;
    windows[0].clip.y0 = y * 8 + windows[0].inner.y0;
    windows[0].clip.x1 = w * 8 + windows[0].clip.x0 - 1;
    windows[0].clip.y1 = h * 8 + windows[0].clip.y0 - 1;
}

void close_win(void)
{
    char FAR *p;
    unsigned n;

    switch (windows[0].type) {
    case 6:
        if (!mouse_centre) {
            free_layer(++win_layer);
            flush_cursor();
        } else {
            p = screen_save;
            n = 0x1400;
            while (n--)
                *p++ = 0;
            draw_sprite(++win_layer, 0, 0, 0L);
            flush_cursor();
            show_layer(win_layer);
        }
        break;
    case 7:
        break;
    default:
        bad_window();
    }
    windows[0] = windows[1];
    windows[1] = windows[2];
    windows[2] = windows[3];
}

/* Draw a window frame into buf: border text along the top and bottom,
 * side characters down the edges, then mask the outermost pixels. */
void draw_frame(int x0, int y0, int x1, int y1, char FAR *buf, unsigned stride)
{
    register unsigned char *s;
    char FAR *dp;
    int w;
    int h;
    int i;
    int j;
    int n;

    w = x1 - x0 - 7;
    h = y1 - y0 - 7;
    n = w / 8 + 1;
    for (i = 0; i != n; i++)
        frame_line[i] = ' ';
    frame_line[i] = 0;
    draw_text(0, 0, frame_line, buf, stride);
    draw_text(0, h, frame_line, buf, stride);
    n = h / 8 + 1;
    for (i = 0; i != n; i++) {
        draw_text(0, i * 8, frame_left, buf, stride);
        draw_text(w, i * 8, frame_right, buf, stride);
    }
    h = (y1 - y0) * stride;
    dp = buf;
    for (i = 0; i != stride; i++) {
        dp[h] = 0;
        *dp++ = 0;
    }
    w = stride - 1;
    h = y1 - y0 + 1;
    dp = buf;
    for (i = 0; i != h; i++) {
        dp[w] &= 0xf0;
        *dp &= 0x0f;
        dp += stride;
    }
    return;

    /* Never reached: copies 8x8 corner images into the frame.  It is in
     * the original, so it stays. */
    for (n = 0; n != 4; n++) {
        switch (n) {
        case 0:
            dp = buf;
            s = frame_corner[0];
            break;
        case 1:
            dp = buf + stride - 4;
            s = frame_corner[1];
            break;
        case 2:
            dp = buf + (y1 - y0 - 8) * stride;
            s = frame_corner[2];
            break;
        case 3:
            dp = buf + (y1 - y0 - 7) * stride - 4;
            s = frame_corner[3];
            break;
        }
        for (i = 0; i != 8; i++) {
            for (j = 0; j != 4; j++)
                *dp++ = *s++;
            dp += stride - 4;
        }
    }
    for (i = 0; i != 8; i++) {
        for (j = 0; j != 4; j++)
            *dp++ = *s++;
        dp += stride - 4;
    }
}

void save_windows(int fd)
{
    file_write(fd, (void FAR *)&windows[1], sizeof windows[1] * 3);
    file_write(fd, (void FAR *)&windows[0], sizeof windows[0]);
}

void load_windows(int fd)
{
    file_read(fd, (void FAR *)&windows[1], sizeof windows[1] * 3);
    file_read(fd, (void FAR *)&windows[0], sizeof windows[0]);
}
