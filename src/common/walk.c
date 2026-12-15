/* cflags: /Zi */
#include "port.h"
/* Walking the player around a room with the direction keys: CS:34AE-...
 * The ends of this original source file are not known yet.
 * Names are provisional, chosen from how the values are used. */

DOS_LAYOUT_BEGIN
struct sprite {
    i16 x, y;
    i16 w, h;
    /* w * h bytes of pixels follow */
};
DOS_LAYOUT_END

struct walk_frame {
    int dx, dy;                 /* step */
    struct sprite FAR *spr;     /* image to draw */
    int delay;                  /* timer ticks before the next step */
};

DOS_LAYOUT_BEGIN
struct room_geom {
    unsigned char bounds[4];    /* ymin, xmax, ymax, xmin */
    unsigned char exits[4][4];  /* x, y, w, h of the exit in each direction */
};
DOS_LAYOUT_END

extern int last_key;
extern int shift_state;
extern int walk_dir;            /* 0 up, 1 right, 2 down, 3 left, -1 none */
extern int cur_dir;
extern int walk_step_no;
extern int walk_enter;
extern int walk_locked;
extern int walk_pause;
extern long walk_time;
extern unsigned char *room_info;    /* [2..5]: room through each exit */
extern int next_room;
extern int player_x, player_y;
extern unsigned char room_ymin, room_xmax, room_ymax, room_xmin;
extern unsigned char exit_rects[4][4];
extern struct room_geom FAR room_geoms[];
extern char FAR walk_images[];
/* Resource names.  The strings live in CONST; until whole files are linked
 * they are referenced at their original addresses. */
extern char walk_geom_res[], walk_anim_res[];
extern struct walk_frame *walk_anim[4];
extern int walk_frames[4];

extern long bios_ticks(void);
extern void flush_cursor(void);
extern void draw_sprite(int, int, int, struct sprite FAR *);
extern void place_sprite(int, int, int, struct sprite FAR *, int);
extern void load_resource(char *, void FAR *);
extern void load_anim(char *, void FAR *);
extern void load_bank(int);
extern void go_room(int);
extern void enter_room(void);
extern int at_exit(void);

int is_walk_key(int key);
void walk_step(void);
void clamp_step(int *px, int *py);

void read_walk_key(void)
{
    int unused;

    if (is_walk_key(last_key)) {
        switch (last_key & 0xff00) {
        case 0x4800:    /* up */
        case 0x8500:
            walk_dir = 0;
            break;
        case 0x4d00:    /* right */
        case 0x8800:
            walk_dir = 1;
            break;
        case 0x5000:    /* down */
        case 0x8600:
            walk_dir = 2;
            break;
        case 0x4b00:    /* left */
        case 0x8700:
            walk_dir = 3;
            break;
        }
    } else if (last_key)
        walk_dir = -1;
}

int is_walk_key(int key)
{
    switch (key & 0xff00) {
    case 0x4800:
    case 0x4d00:
    case 0x5000:
    case 0x4b00:
    case 0x8500:
    case 0x8800:
    case 0x8600:
    case 0x8700:
        return 1;
    }
    return 0;
}

void walk_update(void)
{
    unsigned char room;

    if (walk_locked)
        return;
    if (walk_pause) {
        walk_pause--;
        return;
    }
    if (walk_dir != cur_dir) {
        if ((cur_dir = walk_dir) == -1)
            return;
again:
        if (shift_state & 3) {
            if ((room = room_info[cur_dir + 2]) != 0xff) {
                next_room = room;
                go_room(0);
                shift_state = 0;
                return;
            }
        }
    } else if (walk_dir != -1)
        goto again;
    if (walk_enter) {
        enter_room();
        walk_enter = 0;
    } else if (cur_dir != -1) {
        if (at_exit())
            go_room(0);
        else
            walk_step();
    }
}

void walk_step(void)
{
    long now;
    int mx;
    struct walk_frame *f;
    int dy;

    f = walk_anim[cur_dir];
    f += walk_step_no;
    if (walk_time + f->delay < (now = bios_ticks()))
        walk_time = now;
    else
        return;
    mx = f->dx;
    dy = f->dy;
    clamp_step(&mx, &dy);
    player_x += mx;
    player_y += dy;
    draw_sprite(4, mx, dy, f->spr);
    walk_step_no = (walk_step_no + 1) % walk_frames[cur_dir];
    flush_cursor();
}

void clamp_step(int *px, int *py)
{
    register int pos;
    register int dx;
    int dy;

    dx = *px;
    pos = player_x + dx;
    while (pos > room_xmax * 2 || pos < room_xmin * 2) {
        dx /= 2;
        pos = player_x + dx;
    }
    dy = *py;
    pos = player_y + dy;
    while (pos > room_ymax || pos < room_ymin) {
        dy /= 2;
        pos = player_y + dy;
    }
    *px = dx;
    *py = dy;
    if (!dx && !dy)
        walk_dir = -1;
}

/* Two sibling blocks: MSC lets their locals share frame slots. */
void enter_room(void)
{
    {
        unsigned char FAR *sp;
        unsigned char *dp;
        int i;

        sp = (unsigned char FAR *)&room_geoms[next_room];
        dp = &room_ymin;
        for (i = 0; i != 4; i++)
            *dp++ = *sp++;
        dp = exit_rects[0];
        for (i = 0; i != 16; i++)
            *dp++ = *sp++;
    }
    {
        unsigned char *rectp;
        int dir;

        if (walk_enter)
            cur_dir = -1;
        if (cur_dir != -1)
            dir = (cur_dir + 2) & 3;
        else
            dir = 2;
        if (room_info[dir + 2] != 0xff) {
            rectp = exit_rects[dir];
            player_y = rectp[3] / 2 + rectp[1];
            /* keep the player's x if it is inside both the exit and the
             * room, otherwise put them in the middle of the exit */
            if ((rectp[2] + rectp[0]) * 2 > player_x && player_x > rectp[0] * 2) {
                if (room_xmin * 2 < player_x && room_xmax * 2 > player_x)
                    ;
                else
                    goto centre;
            } else
centre:
                player_x = rectp[0] * 2 + rectp[2];
        } else {
            player_x = room_xmax + room_xmin;
            player_y = (room_ymin + room_ymax) / 2;
        }
        dir = cur_dir == -1 ? 2 : cur_dir;
        place_sprite(4, player_x, player_y, walk_anim[dir]->spr, 0);
    }
}

void load_walk(void)
{
    int cnt;
    char FAR *src;
    int i;
    struct walk_frame *frame;

    load_resource(walk_geom_res, room_geoms);
    load_anim(walk_anim_res, walk_images);
    load_bank(4);
    src = walk_images;
    for (i = 0; i != 4; i++) {
        frame = walk_anim[i];
        for (cnt = 0; cnt != 8; cnt++) {
            frame->spr = (struct sprite FAR *)src;
            src += (((struct sprite FAR *)src)->w * ((struct sprite FAR *)src)->h + 8) / 2 * 2;
            frame++;
        }
    }
}

int at_exit(void)
{
    unsigned char *r;
    register int x;
    register int y;

    if (room_info[cur_dir + 2] != 0xff) {
        r = exit_rects[cur_dir];
        x = r[0] * 2;
        y = r[1];
        if (cur_dir & 1) {
            if (player_y >= y && r[3] + y >= player_y) {
                if (cur_dir == 1) {
                    if (player_x >= x)
                        goto yes;
                } else if (r[2] * 2 + x >= player_x)
                    goto yes;
            }
            return 0;
        } else {
            if (player_x >= x && r[2] * 2 + x >= player_x) {
                if (cur_dir == 2) {
                    if (player_y >= y)
                        goto yes;
                } else if (r[3] + y >= player_y)
                    goto yes;
            }
            return 0;
        }
    } else
        return 0;
yes:
    next_room = room_info[cur_dir + 2];
    return 1;
}
