/* cflags: /Zi */
#include "port.h"
/* Entering a room: CS:0480-05F5.  Names are provisional; the odd local
 * names give the original frame layout (MSC 5.0 orders locals by a hash
 * of their names). */

DOS_LAYOUT_BEGIN
struct obj {            /* 7 bytes, unpadded */
    char room;
    char kind;
    char state;
    char val[2];        /* script position: a DS address */
    char pad[2];
};
DOS_LAYOUT_END

extern void free_layer(int);
extern void flush_cursor(void);
extern void enter_room(void);
extern void blank_panel(void);
extern void panel_full_screen(void);
extern void room_init(int);
#ifdef PLAT_DOS
extern int room_event();        /* really returns a char *: see roomcode.c */
#else
extern char *room_event();
#endif
#ifdef PLAT_DOS
extern void *memset(void *, int, unsigned);
#endif

extern char cur_room;
extern char mouse_centre;
extern i16 clock_stopped;
extern char give_flag;
extern char give_pending;
extern i16 give_id;
extern i32 give_amount;
extern i16 walk_locked;
extern char cur_soft;
extern i16 last_key;
extern i16 walk_dir;
extern i16 cur_dir;
extern i16 walk_pause;
extern i16 next_room;
extern i16 slot_items[4];
extern struct obj room_objs[];

void go_room(int n)
{
    char cf;
    struct obj *pi;
    int i;

    if (cur_room >= 0 && !mouse_centre)
        room_event(3);
    mouse_centre = 0;
    free_layer(4);
    flush_cursor();
    clock_stopped = 0;
    give_flag = -1;
    give_pending = -1;
    give_id = -1;
    give_amount = -1;
    walk_locked = 0;
    cur_soft = -1;
    last_key = 0;
    walk_dir = -1;
    memset(slot_items, -1, 8);
    room_init(cur_room = next_room);
    room_event(0, next_room);
    for (i = 0, pi = room_objs; cf = pi->room, cf != -1; pi++, i++)
        if (cf == next_room) {
            if (pi->state == -1) {
                pi->state = 0;
                *(u16 *)pi->val = DS_OFF(room_event(4, pi->kind & 3, 0));
            }
            slot_items[pi->kind & 3] = i;
        }
    if (next_room == 9 || next_room == 0x1b)
        ;
    else
        enter_room();
    blank_panel();
    room_event(1);
    flush_cursor();
    panel_full_screen();
    room_event(5);
    cur_dir = -1;
    walk_pause = 10;
}

/* Forget the objects in the current room's slots. */
void clear_slots(void)
{
    int i;

    for (i = 0; i != 4; i++)
        if (slot_items[i] != -1)
            room_objs[slot_items[i]].state = -1;
}
