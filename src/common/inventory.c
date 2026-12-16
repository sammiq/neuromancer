/* cflags: /Zi */
#include "port.h"
/* The inventory panel: CS:6BE0-...
 * The end of this original source file is not known yet.
 * Names are provisional, chosen from how the values are used; the odd
 * local names give the original frame layout (MSC 5.0 orders locals by a
 * hash of their names).  Text is the game's own, referred to by address. */

DOS_LAYOUT_BEGIN
struct region {
    i16 x0, y0, x1, y1;
    i16 value;
    i16 key;
};
DOS_LAYOUT_END

DOS_LAYOUT_BEGIN
struct item {
    char id;                    /* 0xff: none */
    char data[3];
};
DOS_LAYOUT_END

extern void open_window();
extern void close_window(void);
extern void draw_lines();
extern void panel_blank(int);
extern void panel_reset_regions(void);
extern void panel_add_region();
extern int poll_input(void);
extern int get_key_event(void);
#ifdef PLAT_DOS
extern char *strcpy(char *, char *);
#endif

int pick_item(int, int);
int count_items(int);
extern i32 input_number();
extern void wait_release(void);
#ifdef PLAT_DOS
extern int sprintf();
#endif
char *item_name(int);
int confirm(void);
void give_item(void);
extern int use_item(struct item *);
extern void erase_soft(void);

extern i16 last_key;
extern i16 next_room;
extern char frame_line[];
extern char cur_item;
extern unsigned char last_item;
extern i16 cur_index;
extern i16 slot_items[4];
extern struct item items[];
extern char inv_actions[];
extern char inv_give[];
extern char inv_erase[];
extern char inv_operate[];
extern char inv_discard[];
extern char inv_sure[];
extern char inv_exit_region[12];
extern i32 drain_timer;
extern char pick_title0[];
extern char pick_title1[];
extern char pick_cash_fmt[];
extern char pick_fmt0[];
extern char pick_fmt1[];
extern char pick_exit[];
extern char pick_more[];
extern char pick_none0[];
extern char pick_none1[];
extern char pick_none[];
extern char pick_exit_region[12];
extern char pick_more_region[12];
extern unsigned char item_flags[];
extern char slot_limit[];
extern char item_names[];
extern char name_buf[];
extern char cash_name_fmt[];
extern char sure_fmt0[];
extern char sure_fmt1[];
extern char sure_prompt[];
extern char sure_regions[2][12];
extern char give_cash_title[];
extern char give_cash_fmt[];
extern char give_title[];
extern i16 give_id;
extern i32 give_amount;
extern char give_pending;

void inventory_menu(void)
{
    struct region rk[4];
    int id;
    int fin;

    open_window(3);
    fin = 0;
    while (!fin) {
        if ((cur_item = pick_item(0, 4)) != -1) {
            panel_blank(1);
            panel_reset_regions();
            strcpy(frame_line, item_name(cur_item));
            draw_lines(frame_line, 8, 8);
            draw_lines(inv_actions, 8, 16);
            panel_add_region(inv_exit_region);
            for (id = 0; id != 4; id++) {
                rk[id].x0 = 64;
                rk[id].y0 = id * 8 + 152;
                rk[id].x1 = 199;
                rk[id].y1 = rk[id].y0 + 7;
            }
            for (id = 0; id != 4; id++)
                if (slot_items[id] != -1)
                    break;
            if (id != 4 || next_room == 0x37) {
                draw_lines(inv_give, 8, 40);
                rk[2].key = 'g';
                rk[2].value = 'g';
                id = 48;
                panel_add_region(&rk[2]);
            } else
                id = 40;
            if (cur_item == 0x53 || cur_item >= 0x1d && cur_item <= 0x34) {
                last_item = cur_item;
                draw_lines(inv_erase, 8, id);
                if (id == 40)
                    id = 2;
                else
                    id = 3;
                rk[id].key = 'e';
                rk[id].value = 'e';
                panel_add_region(&rk[id]);
            }
            draw_lines(inv_operate, 8, 24);
            draw_lines(inv_discard, 8, 32);
            rk[0].key = 'o';
            rk[0].value = 'o';
            rk[1].key = 'd';
            rk[1].value = 'd';
            panel_add_region(&rk[0]);
            panel_add_region(&rk[1]);
            last_key = 0;
            poll_input();
            while ((id = get_key_event()) == -1)
                poll_input();
            switch (id) {
            case 'x':
                fin = 1;
                break;
            case 'g':
                give_item();
                fin = 1;
                break;
            case 'o':
                if (use_item(&items[cur_index]))
                    return;
                break;
            case 'd':
                if (cur_item != 0x53 && cur_item != 0x7f) {
                    panel_blank(1);
                    draw_lines(inv_sure, 56, 8);
                    if (confirm())
                        items[cur_index].id = 0xff;
                }
                break;
            case 'e':
                erase_soft();
                break;
            }
        } else
            fin = 1;
    }
    close_window();
}

/* Let the player pick an item, four to a page: kind 0 lists what the
 * player carries (cash first), otherwise the second list.  Sets
 * cur_index; returns the item, or -1. */
int pick_item(int kind, int nshow)
{
    unsigned char cl;
    struct region regsm[4];
    int na;
    int sparec;
    int ixn;
    struct item *basec;
    char idxj[4];
    int counte;
    int cash;
    struct region *ri;
    char mark;
    struct item *p;
    char ids[4];

    counte = count_items(kind);
    counte += kind == 0;
    while (counte != 0) {
        cash = kind == 0;
        if (kind == 0)
            basec = p = items;
        else
            basec = p = items + 32;
        na = 0;
        while (na != counte) {
            panel_blank(1);
            if (kind == 0)
                draw_lines(pick_title0, 56, 8);
            else
                draw_lines(pick_title1, 8, 8);
            panel_reset_regions();
            nshow = (counte - na > 4) ? 4 : counte - na;
            ri = regsm;
            ixn = 0;
            while (ixn != nshow) {
                ri->value = ixn;
                if (cash) {
                    ids[ixn] = 0x7f;
                    sprintf(frame_line, pick_cash_fmt, drain_timer);
                    na++;
                    ixn++;
                    cash = 0;
                } else {
                    mark = p->data[1] ? '-' : ' ';
                    if ((cl = p->id) != 0xff) {
                        ids[ixn] = cl;
                        idxj[ixn] = p - basec;
                        mark = p->data[1] ? '-' : ' ';
                        if (basec == items)
                            sprintf(frame_line, pick_fmt0, ixn + 1, mark, item_name(p->id));
                        else
                            sprintf(frame_line, pick_fmt1, ixn + 1, mark, item_name(p->id),
                                    p->data[0]);
                        na++;
                        ixn++;
                        p++;
                    } else {
                        p++;
                        continue;
                    }
                }
                draw_lines(frame_line, 8, ixn * 8 + 8);
                ri->x0 = 64;
                ri->y0 = ixn * 8 + 136;
                ri->x1 = 223;
                ri->y1 = ixn * 8 + 143;
                ri->key = ixn + '0';
                panel_add_region(ri++);
            }
            panel_add_region(pick_exit_region);
            draw_lines(pick_exit, 40, 48);
            if (counte > 4) {
                panel_add_region(pick_more_region);
                draw_lines(pick_more, 80, 48);
            }
            last_key = 0;
            poll_input();
            while ((ixn = get_key_event()) == -1)
                poll_input();
            if (ixn == 10)
                return -1;
            else if (ixn != 11) {
                cur_index = idxj[ixn];
                return ids[ixn];
            }
        }
    }
    panel_blank(1);
    if (kind == 0)
        draw_lines(pick_none0, 56, 8);
    else
        draw_lines(pick_none1, 8, 8);
    draw_lines(pick_none, 50, 40);
    wait_release();
    return -1;
}

/* Put count of an item in the first free slots of its list (the
 * carried list for items flagged 0xc0, otherwise the second list, up to
 * a limit set by last_item).  Nonzero if they all fitted. */
int add_item(int id, int count, int a, int b)
{
    int i;
    int max;
    struct item *p;

    if (item_flags[id] & 0xc0) {
        p = items;
        max = 32;
    } else {
        p = items + 32;
        if (last_item != 0x53)
            max = slot_limit[last_item];
        else
            max = 32;
    }
    for (i = 0; i != max && count; p++) {
        if (p->id == -1) {
            p->id = id;
            p->data[0] = a;
            p->data[1] = b;
            count--;
        } else
            i++;
    }
    return !count;
}

int count_items(int kind)
{
    int n;
    int i;
    struct item *p;

    if (kind)
        p = items + 32;
    else
        p = items;
    for (n = i = 0; i != 32; i++, p++)
        if (p->id != -1)
            n++;
    return n;
}

int has_item(int id)
{
    int i;
    struct item *p;

    if (item_flags[id] & 0xc0)
        p = items;
    else
        p = items + 32;
    for (i = 0; i != 32; i++, p++)
        if (p->id == id)
            return 1;
    return 0;
}

void remove_item(int id, int count)
{
    int i;
    struct item *p;

    if (item_flags[id] & 0xc0)
        p = items;
    else
        p = items + 32;
    for (i = 0; i != 32 && count; i++, p++)
        if (p->id == id)
            p->id = -1;
}

/* An item's name: the id'th string of item_names, or the cash amount. */
char *item_name(int id)
{
    char *p;

    if (id == 0x7f) {
        sprintf(name_buf, cash_name_fmt, drain_timer);
        return name_buf;
    }
    for (p = item_names; id; id--)
        while (*p++)
            ;
    return p;
}

/* Ask whether to go ahead with the current item; the region chosen. */
int confirm(void)
{
    int key;

    if (cur_item <= 0x1c)
        sprintf(frame_line, sure_fmt0, item_name(cur_item), (items + 32)[cur_index].data[0]);
    else
        sprintf(frame_line, sure_fmt1, item_name(cur_item));
    draw_lines(frame_line, 16, 24);
    draw_lines(sure_prompt, 8, 40);
    panel_reset_regions();
    panel_add_region(sure_regions[0]);
    panel_add_region(sure_regions[1]);
    last_key = 0;
    poll_input();
    while ((key = get_key_event()) == -1)
        poll_input();
    return key;
}

/* Offer the current item (or an amount of cash) to whoever is here. */
void give_item(void)
{
    i32 amt;

    if (cur_item == 0x7f) {
again:
        panel_blank(1);
        draw_lines(give_cash_title, 8, 16);
        sprintf(frame_line, give_cash_fmt, drain_timer);
        draw_lines(frame_line, 8, 8);
        if ((amt = input_number(8, 1, 8, 24)) != -1L) {
            if (amt > drain_timer)
                goto again;
            else
                drain_timer -= amt;
        }
        if (amt == -1L)
            amt = 0;
    } else {
        panel_blank(1);
        draw_lines(give_title, 80, 8);
        if (!confirm())
            return;
        items[cur_index].id = -1;
    }
    give_id = cur_item;
    give_amount = amt;
    give_pending = 1;
}
