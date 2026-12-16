/* cflags: /Zi */
#include "port.h"
/* layers.c: sprite layers, the blitter and text drawing, in C for ports
 * (on DOS they are assembly: src/dos/layers.asm, blit.asm and draw_text
 * in lowlevel.asm).
 *
 * Images are 4 bits a pixel, two to a byte, the left pixel in the high
 * nibble, after an 8-byte header (struct sprite): the hot spot x and y
 * (the image is drawn that far up and left of its position), the width in
 * bytes and the height.
 *
 * The screen is 320x200 and made of up to 11 layers, each showing one
 * image; layer 0 is on top (the mouse cursor), layer 10 at the bottom (the
 * full-screen picture).  Each layer draws through its own colour tables
 * in xlat_tbl: 512 bytes, 256 for even screen rows and 256 for odd ones,
 * each translating a byte (a pair of pixels).  Mode 0 draws with colour 0
 * transparent, mode 1 draws every pixel.
 *
 * Changes wait for flush_cursor, which redraws the area each changed layer
 * covered and covers now, from the bottom layer up, and shows it with
 * plat_show.  As on DOS, areas are whole groups of 4 pixels across. */

#ifndef PLAT_DOS

#define SCREEN_W 320
#define SCREEN_H 200
#define NLAYERS  11

DOS_LAYOUT_BEGIN
struct sprite {
    i16 x, y;
    i16 w, h;           /* width in bytes */
};
DOS_LAYOUT_END

struct layer {
    unsigned char used;         /* 0: empty */
    unsigned char mode;         /* 0 transparent colour 0, 1 opaque */
    unsigned char state;        /* 0 drawn, 1 changed, 2 to be removed */
    int x, y;                   /* position */
    int dx, dy;                 /* move at the next flush */
    struct sprite *next;        /* image from the next flush */
    struct sprite *shown;       /* image on the screen */
};

struct rect {
    int x0, y0, x1, y1;
};

extern unsigned char xlat_tbl[];        /* 11 x 512 colour tables */
extern unsigned char text_colors[4];    /* a pair of font bits: 2 pixels */

void flush_cursor(void);

static struct layer layers[NLAYERS];
static struct layer *cur_layer;         /* being flushed */
static unsigned char screen[SCREEN_H][SCREEN_W];

static struct layer *layer_n(int n)
{
    if (n < 0 || n >= NLAYERS) {
        printf("layers: no layer %d\n", n);
        exit(1);
    }
    return &layers[n];
}

void layers_init(void)
{
    memset(layers, 0, sizeof layers);
}

void free_layer(int n)
{
    layer_n(n)->state = 2;
}

void show_layer(int n)
{
    layer_n(n)->used = 0;
}

/* Put image s in layer n at x, y, replacing what was there. */
void place_sprite(int n, int x, int y, struct sprite *s, int mode)
{
    struct layer *l = layer_n(n);

    if (l->used) {
        free_layer(n);
        flush_cursor();
    }
    memset(l, 0, sizeof *l);
    l->x = x;
    l->y = y;
    l->next = l->shown = s;
    l->mode = mode & 1;
    l->used = 1;
    l->state = 1;
}

/* Move layer n by dx, dy at the next flush, and show s if not null. */
void draw_sprite(int n, int dx, int dy, struct sprite *s)
{
    struct layer *l = layer_n(n);

    l->state = 1;
    l->dx = dx;
    l->dy = dy;
    if (s)
        l->next = s;
}

/* The same, to x, y. */
void draw_cursor(int n, int x, int y, struct sprite *s)
{
    struct layer *l = layer_n(n);

    l->state = 1;
    l->dx = x - l->x;
    l->dy = y - l->y;
    if (s)
        l->next = s;
}

/* The screen area of image s at x, y. */
static void sprite_rect(struct rect *r, int x, int y, struct sprite *s)
{
    r->x0 = x - s->x;
    r->y0 = y - s->y;
    r->x1 = r->x0 + s->w * 2 - 1;
    r->y1 = r->y0 + s->h - 1;
}

/* Draw layer l into the screen, inside clip. */
static void draw_layer(struct layer *l, int n, const struct rect *clip)
{
    struct sprite *s = l->shown;
    const unsigned char *pix = (const unsigned char *)(s + 1);
    struct rect r;
    int x0, x1, y, x, c, pair;
    const unsigned char *tbl;
    unsigned char left, right;

    sprite_rect(&r, l->x, l->y, s);
    if (r.x0 < clip->x0) r.x0 = clip->x0;
    if (r.y0 < clip->y0) r.y0 = clip->y0;
    if (r.x1 > clip->x1) r.x1 = clip->x1;
    if (r.y1 > clip->y1) r.y1 = clip->y1;
    if (r.x0 > r.x1 || r.y0 > r.y1)
        return;
    /* whole pairs of screen pixels: the colour tables work on pairs */
    x0 = r.x0 & ~1;
    x1 = r.x1 | 1;
    for (y = r.y0; y <= r.y1; y++) {
        const unsigned char *row = pix + (y - (l->y - s->y)) * s->w;

        tbl = xlat_tbl + n * 512 + (y & 1) * 256;
        for (x = x0; x <= x1; x += 2) {
            /* the image's pixels at x and x+1; 0 outside the area drawn */
            c = x - (l->x - s->x);
            left = (x >= r.x0 && x <= r.x1)
                 ? (row[c >> 1] >> ((c & 1) ? 0 : 4)) & 15 : 0;
            c++;
            right = (x + 1 >= r.x0 && x + 1 <= r.x1)
                  ? (row[c >> 1] >> ((c & 1) ? 0 : 4)) & 15 : 0;
            pair = tbl[left << 4 | right];
            if (l->mode) {
                if (x >= r.x0 && x <= r.x1)
                    screen[y][x] = pair >> 4;
                if (x + 1 >= r.x0 && x + 1 <= r.x1)
                    screen[y][x + 1] = pair & 15;
            } else {            /* colour 0 (before translating) shows through */
                if (left)
                    screen[y][x] = pair >> 4;
                if (right)
                    screen[y][x + 1] = pair & 15;
            }
        }
    }
}

/* Redraw area r from layers top..0 (the bottom one first) and show it. */
static void redraw(const struct rect *r, int top)
{
    struct layer *l;
    int n, y;

    for (y = r->y0; y <= r->y1; y++)
        memset(&screen[y][r->x0], 0, r->x1 - r->x0 + 1);
    for (n = top; n >= 0; n--) {
        l = &layers[n];
        if (!l->used)
            continue;
        if (l == cur_layer && l->state == 2) {
            l->used = 0;
            continue;
        }
        draw_layer(l, n, r);
    }
    plat_show(r->x0, r->y0, r->x1 - r->x0 + 1, r->y1 - r->y0 + 1,
              &screen[r->y0][r->x0], SCREEN_W);
}

/* Whole groups of 4 pixels across, inside the screen. */
static void fit_rect(struct rect *r)
{
    if (r->x0 < 0) r->x0 = 0;
    if (r->y0 < 0) r->y0 = 0;
    if (r->x1 > SCREEN_W - 1) r->x1 = SCREEN_W - 1;
    if (r->y1 > SCREEN_H - 1) r->y1 = SCREEN_H - 1;
    r->x0 &= ~3;
    r->x1 |= 3;
}

/* Redraw what changed, top layer first, and apply the pending moves. */
void flush_cursor(void)
{
    struct rect was, now;
    int n;

    for (n = NLAYERS - 1; n >= 0; n--) {
        struct layer *l = &layers[n];

        cur_layer = l;
        if (l->used && l->state) {
            sprite_rect(&was, l->x, l->y, l->shown);
            sprite_rect(&now, l->x + l->dx, l->y + l->dy, l->next);
            if (now.x0 < was.x0) was.x0 = now.x0;
            if (now.y0 < was.y0) was.y0 = now.y0;
            if (now.x1 > was.x1) was.x1 = now.x1;
            if (now.y1 > was.y1) was.y1 = now.y1;
            fit_rect(&was);
            l->x += l->dx;
            l->y += l->dy;
            l->dx = l->dy = 0;
            l->shown = l->next;
            if (was.x0 <= was.x1 && was.y0 <= was.y1)
                redraw(&was, NLAYERS - 1);
        }
        l->state = 0;
    }
    cur_layer = NULL;
}

/* Redraw a rectangle with every layer. */
void show_rect_pic(int x0, int y0, int x1, int y1)
{
    struct rect r;

    r.x0 = x0; r.y0 = y0; r.x1 = x1; r.y1 = y1;
    fit_rect(&r);
    if (r.x0 <= r.x1 && r.y0 <= r.y1)
        redraw(&r, NLAYERS - 1);
}

/* Redraw a rectangle with layers n..0 only. */
void show_rect(int n, int x0, int y0, int x1, int y1)
{
    struct rect r;

    r.x0 = x0; r.y0 = y0; r.x1 = x1; r.y1 = y1;
    fit_rect(&r);
    if (r.x0 <= r.x1 && r.y0 <= r.y1)
        redraw(&r, n);
}

/* Move the area x0..x1, y0..y1 of image s up n rows, filling the n rows at
 * the bottom with colour 15.  x in pixels, whole groups of 4. */
void scroll_up(struct sprite *s, int x0, int y0, int x1, int y1, int n)
{
    unsigned char *pix = (unsigned char *)(s + 1);
    int stride = s->w;
    int bytes = ((x1 - x0 + 1) >> 2) * 2;
    int rows = y1 - y0 + 1 - n;
    int y;

    if (bytes <= 0 || rows <= 0)
        return;
    for (y = 0; y < rows; y++)
        memmove(pix + (y0 + y) * stride + x0 / 2,
                pix + (y0 + y + n) * stride + x0 / 2, bytes);
    for (y = 0; y < n; y++)
        memset(pix + (y0 + rows + y) * stride + x0 / 2, 0xff, bytes);
    plat_wait_frame();          /* a step of the text scroll, see platform.h */
}

/* Draw s at x, y (x even) in the 8x8 font into buf, stride bytes a row:
 * each pair of font bits becomes a byte, through text_colors. */
void draw_text(int x, int y, char *s, char *buf, int stride)
{
    const unsigned char *font = plat_font8x8();
    unsigned char *dst = (unsigned char *)buf + stride * y + x / 2;
    const unsigned char *glyph;
    int row, bits;

    for (; *s; s++, dst += 4) {
        glyph = font + (unsigned char)*s * 8;
        for (row = 0; row < 8; row++) {
            bits = glyph[row];
            dst[row * stride + 0] = text_colors[bits >> 6 & 3];
            dst[row * stride + 1] = text_colors[bits >> 4 & 3];
            dst[row * stride + 2] = text_colors[bits >> 2 & 3];
            dst[row * stride + 3] = text_colors[bits & 3];
        }
    }
}

#endif
