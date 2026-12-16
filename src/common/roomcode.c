/* cflags: /Zi */
#include "port.h"
/* Room code: the per-room script block loaded at DS:A8E8 and the calls
 * into it, site commands, animations: CS:05F6-24F6 (a nop pad follows, so
 * the original file ends there).  Names are provisional; the odd local names give the original frame
 * layout (MSC 5.0 orders locals by a hash of their names).  Text is the
 * game's own, referred to by address. */

/* The header of the loaded room block; offsets are from its start. */
DOS_LAYOUT_BEGIN
struct rbuf {
#ifdef PLAT_DOS
    void (FAR *fn)();   /* site_handler: the block's code calls it */
#else
    u16 fn[2];          /* CPU_TRAP_SEG:0000, see port.h */
#endif
    u16 state;          /* DS offset of link_state */
    i16 offs[1];
};
DOS_LAYOUT_END

#ifdef PLAT_DOS
extern void printf(char *);
#endif
extern unsigned char wait_release(void);
extern void quit_game(void);
extern void show_lines(char *);
extern void draw_lines();
extern void FAR site_handler();
extern void anim_tick(void);
void room_enter(void);
extern void obj_say(int, int, int, int);
extern void message_wait(char *);
extern void message_window(char *);
extern int message_key(char *);
extern void close_window(void);
extern void type_line(char *, int, int, int);
extern i16 player_x, player_y;
extern i16 text_mode;       /* nonzero: the room asks for typed text */
extern i16 text_col, text_row;
#ifdef PLAT_DOS
extern int script_cmp(char *);          /* returns the next op's address */
extern int script_test(char *);
#else
extern unsigned char *script_cmp(unsigned char *);
extern unsigned char *script_test(unsigned char *);
#endif
extern int add_item();
extern int enter_cmd(int);
extern void go_room(int);
#ifdef PLAT_DOS
extern int tolower(int);
#endif

extern struct rbuf room_buf;
extern unsigned char *room_info;
extern char link_state[];
extern unsigned char room_tbl[];
extern char room_slots[];
extern i16 next_room;
extern unsigned char visited[];
extern char msg_bad_op[];
extern char msg_room_end[];
extern char msg_bad_script[];
extern char link_buf[];
extern i16 walk_enter;
extern i16 walk_locked;
extern char give_flag;
extern i16 slot_items[4];
extern i16 say_tbl[];

DOS_LAYOUT_BEGIN
struct obj {            /* 7 bytes, unpadded */
    char room;
    char kind;
    char state;
    char val[2];        /* script position, or a value */
    unsigned char x, y;
};
DOS_LAYOUT_END
extern struct obj room_objs[];

/* used by site_handler */
DOS_LAYOUT_BEGIN
struct site {
    char pad0;
    unsigned char branches;
    char pad[4];
    i16 lines;
    i16 pad2;
    i16 words;
    i16 targets;
    i16 script;
    u16 state;          /* DS offset of link_state */
    i32 handler;        /* far address of site_handler */
};
DOS_LAYOUT_END
extern struct site *cur_site;
extern unsigned char *script_base;
extern char frame_line[];
extern char levels[];
extern char msg_flag2;
extern unsigned char clock_day;
extern i32 drain_timer;
extern i16 n_choices;
extern i16 site_result;
extern i32 acct0, acct1, xfer_amount, xfer_total;
extern char bonus_given;
extern unsigned char tries, menu_pick, rank;
extern char msg_level_try[], msg_level_ok[], msg_level_fail[];
extern char fmt_amount[], fmt_price[], fmt_cost[], msg_bad_site[];
extern void clear_slots(void);
extern int shop(int, int);
extern int has_item(int);
extern void remove_item(int, int);
extern int find_word(char *, int);
extern void script_line(int, int, int, int);
extern int sell_upgrades(void);
extern int buy_upgrades(int);
extern int add_item();
extern int count_items(int);
extern void buy_levels(int);
extern void win_blank_line(int);
extern void win_print_new(char *, int, int);
extern void win_wipe(void);
extern void delay(int);
extern void FAR sound_event(int);
extern int search_text(char *, char *, int);
extern void trade_menu(void);
extern void settle_menu(int);
extern void bank_open(void);
extern void bank_show(void);
extern void acct_withdraw(void);
extern void acct_deposit(void);
extern void show_res_text(int, int);
extern int input_line(char *, int, int, int);
#ifdef PLAT_DOS
extern int strcmpi(char *, char *);
#endif
#ifdef PLAT_DOS
extern int sprintf();
#endif
extern int is_number(char *);
#ifdef PLAT_DOS
extern i32 atol(char *);
#endif
extern void clear_regions(void);
extern void add_key_region(int, int, int, int, int);
extern int wait_menu_event(int);
extern char *nth_string(char *, int);
#ifdef PLAT_DOS
extern int rand(void);
#endif
extern void anim_set(int, int);
extern void room_pic(int);
extern char inv_list[];
#ifdef PLAT_DOS
extern char *memset(char *, int, unsigned);
#endif
extern void draw_lines();
extern void update_mouse(void);
extern int poll_input(void);
#ifdef PLAT_DOS
extern int strnicmp(char *, char *, int);
#endif
int is_text_char(int);
extern char *FAR date_string(int);
extern void input_text(char *, int, int, int, int, int, int);
#ifdef PLAT_DOS
extern char *strupr(char *);
#endif
#ifdef PLAT_DOS
extern char *strstr(char *, char *);
#endif
extern char search_rank;
extern unsigned char trade_stock[2], trade_held[2];
extern unsigned char trade_price[2], trade_item[2];
extern u16 trade_total;
extern i16 trade_flag, trade_paid;
extern char fmt_settle_total[], fmt_settle_paid[], fmt_settle_due[];
extern void update_timers(void);
#ifdef PLAT_DOS
extern int atoi(char *);
#endif
extern char msg_flag1;
extern char fmt_bank_cash[], fmt_bank_saved[];
extern char text_lines[];
extern char FAR text_save[];
extern void far_memcpy(char FAR *, char FAR *, int);
extern void load_resource(char *, void FAR *);
extern void win_print_at(char *, int, int);
extern char *item_name();
extern char *inv_entries;
extern char fmt_res_name[], msg_list_a[], msg_list_b[], msg_list_exit[], msg_list_more[];
extern char fmt_inv_line[], fmt_inv_item[];
void list_header(int, int, char *);
void list_line(int, int, int);
char *next_thing(int);
void list_header_a(int, int);
void list_line_a(int, int);
void list_header_b(int, int);
void list_line_b(int, int);
extern void open_win(int, int, int, int, int, char FAR *);
extern void close_win(void);
extern int choose(int, int, void (*)(), void (*)(), int, int, int);
extern char FAR ice_win[];
extern char deck_slots[], items[];

DOS_LAYOUT_BEGIN
struct frame {
    i16 delay;          /* ticks to show it */
    i16 ofs;            /* of its picture, from the end of the frame list */
};
DOS_LAYOUT_END
struct anim {           /* 14 bytes */
    int n;              /* frames */
    struct frame FAR *data;
    struct frame FAR *end;  /* the pictures follow the frame list */
    int wait;
    int t;              /* current frame */
};
extern i32 anim_last;
extern char FAR room_frame[];
extern char FAR win_default_buf[];
extern void unpack_pic(char FAR *, char FAR *, int);
extern i32 bios_ticks(void);
extern void show_rect_pic(int, int, int, int);
void anim_draw(unsigned char FAR *);
extern i16 video_mode;
extern char xlat_tbl[];
extern unsigned char nib_tbl0[], nib_tbl1[];
extern unsigned char nib_idx0[], nib_idx1[];
#ifdef PLAT_DOS
extern struct anim anims[];
#else
struct anim anims[4];                   /* native: it holds pointers */
#endif
extern i16 anim_count, anim_delay;
extern i16 anim_state[4];
extern i16 FAR anim_data[];
extern char msg_trade[], fmt_trade_n[], fmt_trade_price[];
extern char msg_search_date[], msg_search_body[], msg_search_ask0[], msg_search_ask1[];
/* An object's script position: the DS address of its next op. */
#define POS(o) (*(u16 *)(o)->val)

void room_call(int);
void room_text(void);

/* Everything the game asks of the current room goes through here. */
char *room_event(int op, int a, int b)
{
    char *p;

    switch (op) {
    case 0:
        room_info = room_tbl + a * 6;
        room_buf.state = DS_OFF(link_state);
#ifdef PLAT_DOS
        room_buf.fn = site_handler;
#else
        room_buf.fn[0] = 0;
        room_buf.fn[1] = CPU_TRAP_SEG;
#endif
        break;
    case 4:
        p = (char *)&room_buf + room_buf.offs[a];
        return (char *)&room_buf + ((i16 *)p)[b];
    case 2:
        anim_tick();
    case 1:
    case 3:
        room_call(room_buf.offs[op + 3]);
        break;
    case 5:
        room_text();
        break;
    case 6:
        room_enter();
        break;
    case 8:
        return room_slots + a * 4;
    default:
        printf(msg_bad_op);
        wait_release();
        quit_game();
    }
}

/* Call the room block's code at offset off. */
void room_call(int off)
{
#ifdef PLAT_DOS
    void (FAR *fp)();

    fp = (void (FAR *)())((char *)&room_buf + off);
    (*fp)();
#else
    script_call((unsigned char *)&room_buf, off);
#endif
}

/* The room's description: the long one the first time, then the short. */
void room_text(void)
{
    register char *po;
    unsigned char idxj;
    unsigned char bit;

    bit = 0x80 >> (next_room & 7);
    idxj = next_room >> 3;
    if (visited[idxj] & bit) {
        po = (char *)&room_buf + room_buf.offs[0];
        while (*po++)
            ;
        show_lines(po);
    } else {
        visited[idxj] |= bit;
        show_lines((char *)&room_buf + room_buf.offs[0]);
    }
    draw_lines(msg_room_end);
}

/* Run one step of the script of each object in the room. */
void room_enter(void)
{
    struct obj *o;
    int iv;
    int sparec;         /* unused */
    int ju;             /* unused */
    register unsigned char *op;

    for (iv = 3; iv >= 0; iv--) {
        if (slot_items[iv] != -1) {
        o = &room_objs[slot_items[iv]];
        op = (unsigned char *)DS_PTR(POS(o));
        switch (*op) {
        case 0:
            POS(o) = DS_OFF(room_event(4, o->kind & 3, 0));
            break;
        case 1:
            obj_say(op[1], 0, o->x, o->y);
            POS(o) += 2;
            give_flag = -1;
            break;
        case 2:
            obj_say(op[1], 1, 0, 0);
            POS(o) += 2;
            break;
        case 3:
            POS(o) = DS_OFF(room_event(4, o->kind & 3, op[1]));
            break;
        case 4:
            POS(o) = DS_OFF(op + ((op[2] << 8) + op[1]) + 1);
            break;
        case 5:
        case 6:
        case 7:
        case 8:
            POS(o) = DS_OFF(script_cmp(op));
            break;
        case 9:
        case 10:
        case 11:
        case 12:
            POS(o) = DS_OFF(script_test(op));
            break;
        case 13: {
            int endh;   /* unused */
            unsigned char *qn;
            register unsigned char *kd;

            for (qn = (unsigned char *)link_buf, kd = op + 3; tolower(*qn) == tolower(*kd) && *kd; qn++, kd++)
                ;
            if (*qn == *kd)
                POS(o) = DS_OFF(kd + 3);
            else {
                while (*kd)
                    kd++;
                kd++;
                POS(o) = DS_OFF(kd + ((kd[1] << 8) + kd[0]));
            }
            break;
        }
        case 16:
            walk_enter = 1;
            next_room = op[1];
            go_room(1);
            break;
        case 17:
            walk_locked++;
            POS(o)++;
            break;
        case 18:
            walk_locked = 0;
            POS(o)++;
            break;
        case 19: {
            unsigned char *t;

            t = room_tbl + op[1] * 6;
            t[0] = op[2];
            t[1] = op[3];
            POS(o) += 4;
            break;
        }
        case 22: {
#ifdef PLAT_DOS
            char FAR *cp;

            cp = (char FAR *)&room_buf;
            cp += (op[2] << 8) + op[1];
            (*(void (FAR *)())cp)();
#else
            script_call((unsigned char *)&room_buf, (op[2] << 8) + op[1]);
#endif
            POS(o) += 3;
            break;
        }
        case 14:
        case 15: {
            i16 *v;

            v = (i16 *)(link_state + ((op[2] << 8) + op[1]));
            *v = (op[4] << 8) + op[3];
            POS(o) += 5;
            break;
        }
        case 20:
            add_item(op[1], op[2], op[3], op[4]);
            POS(o) += 5;
            break;
        case 21: {
            i16 *v;

            v = (i16 *)(link_state + ((op[2] << 8) + op[1]));
            *v += (op[4] << 8) + op[3];
            POS(o) += 5;
            break;
        }
        case 23:
            enter_cmd(0);
            POS(o)++;
            break;
        case 24: {
            i16 *pt;

            pt = say_tbl;
            obj_say(pt[op[1]], 0, o->x, o->y);
            POS(o) += 2;
            give_flag = -1;
            break;
        }
        case 25:
            POS(o)++;
            break;
        default:
            printf(msg_bad_script);
            wait_release();
            quit_game();
        }
        }
    }
}

/* Show string n of the room's text: as speech at x, y (mode 0) or as a
   block of lines. */
void obj_say(int n, int mode, int x, int y)
{
    char *p;
    int ox, oy;
    int i;

    p = (char *)&room_buf + room_buf.offs[0];
    for (i = 0; i != n; i++)
        while (*p++)
            ;
    if (mode == 0) {
        ox = player_x;
        oy = player_y;
        player_x = x * 2;
        player_y = y;
        message_wait(p);
        player_x = ox;
        player_y = oy;
    } else
        show_lines(p);
}

/* Show the room's prompt pages, then let the player type a reply or
   press a key.  Escape aborts when esc_ok is set. */
int enter_cmd(int esc_ok)
{
    char *p, *q;
    int ck, ie, n;

    p = (char *)&room_buf + room_buf.offs[0];
    if (*room_info == 0xff)
        return 0;
    for (ie = 0; ie != *room_info; ie++)
        while (*p++)
            ;
    if ((n = room_info[1]) != 0) {
        ck = -1;
        while (ck == -1) {
            q = p;
            for (ie = 0; ie != n; ie++) {
                ck = message_key(q);
                if (ck == 0xd)
                    break;
                else if (ck == 0x1b && esc_ok)
                    return;
                else
                    ck = -1;
                while (*q++)
                    ;
            }
        }
    }
    if (text_mode) {
        message_window(q);
        type_line(link_buf, text_col, text_row, 16);
        close_window();
    } else {
        message_window(q);
        wait_release();
        close_window();
    }
    give_flag = ie + *room_info;
    link_state[0] = 0;
}

#define SITE_STR(n) nth_string(cur_site->lines + script_base, n)

/* Commands a site's script can ask the game to carry out. */
void FAR site_handler(int cmd, unsigned a, int b, int c, int d)
{
    switch (cmd) {
    case 0:
        clear_slots();
        break;
    case 1:
        site_result = shop(a, b);
        break;
    case 2:
        site_result = has_item(a);
        break;
    case 3:
        remove_item(a, b);
        break;
    case 4:
        ((void (*)())obj_say)(a, b);
        break;
    case 5:
        site_result = find_word(DS_PTR(a), b);
        break;
    case 6:
        script_line(a, 1, 15, 1);
        break;
    case 7:
        wait_release();
        break;
    case 8:
        site_result = sell_upgrades();
        break;
    case 9:
        site_result = buy_upgrades(a);
        break;
    case 10:
        site_result = add_item(a, b, c, d);
        break;
    case 11:
        site_result = count_items(a);
        break;
    case 12:
        ((void (*)())obj_say)(a, b);
        break;
    case 13:
        buy_levels(a);
        break;
    case 14:
        win_blank_line(14);
        win_print_new(msg_level_try, 4, 14);
        delay(20);
        if (levels[a] >= 0 && levels[a] < b) {
            levels[a] = b;
            win_print_new(msg_level_ok, 16, 14);
            sound_event(11);
            delay(20);
            break;
        }
        sound_event(6);
        win_print_new(msg_level_fail, 16, 14);
        delay(20);
        break;
    case 15:
        if (search_text(DS_PTR(a), DS_PTR(b), c))
            msg_flag2 = clock_day + 1;
        break;
    case 16:
        trade_menu();
        break;
    case 17:
        settle_menu(a);
        break;
    case 18:
        bank_open();
        break;
    case 19:
        bank_show();
        break;
    case 20:
        acct_withdraw();
        break;
    case 21:
        acct_deposit();
        break;
    case 22:
        show_res_text(a, b);
        break;
    case 23: {
        unsigned char *pw;

        site_result = 0;
        if (input_line(frame_line, b, c, a) != -1) {
            pw = d + script_base;
            if (strcmpi(pw, frame_line) == 0)
                site_result = 1;
        }
        break;
    }
    case 24:
        sprintf(frame_line, fmt_amount, xfer_amount = a == 0 ? acct0 : acct1);
        win_print_new(frame_line, 13, 5);
        break;
    case 25: {
        i32 have;

    again:
        if (input_line(frame_line, 0, 10, 8) == -1)
            goto again;
        if (!is_number(frame_line))
            goto again;
        xfer_amount = atol(frame_line);
        have = a == 0 ? acct0 : acct1;
        if (have < xfer_amount)
            goto again;
        break;
    }
    case 26:
        if (a == 0)
            acct0 -= xfer_amount;
        else
            acct1 -= xfer_amount;
        xfer_total += xfer_amount;
        break;
    case 27: {
        unsigned char *pt;

        site_result = 0;
        if ((pt = next_thing(1)) == 0)
            break;
        if (pt[0] == 10 && pt[1] == 6 && bonus_given == 0) {
            site_result = 1;
            drain_timer += 7500;
            bonus_given = 1;
        }
        break;
    }
    case 28: {
        int top, i, j;
        i16 *pp;

        clear_regions();
        add_key_region(14, 15, 4, 10, 0x78);
        add_key_region(19, 15, 4, 11, 0x6d);
        pp = (i16 *)(b + script_base);
        top = 0;
        for (;;) {
            for (i = 6; i != a; i++)
                win_blank_line(i);
            j = top + 10;
            for (i = 6; i != a; i++) {
                win_print_new(SITE_STR(j), 0, i);
                if (j < 0x22 || a != 12) {
                    sprintf(frame_line, fmt_price, pp[j - 10]);
                    win_print_new(frame_line, 0x21, i);
                }
                j++;
                if (j == 0x22)
                    break;
            }
            if ((i = wait_menu_event(0)) == 10)
                return;
            else {
                top += a - 6;
                if (top >= 24)
                    top = 0;
            }
        }
    }
    case 29: {
        unsigned char *pve, *pk;
        int n;

        pk = a + script_base;
        pve = b + script_base;
        for (;;) {
            win_wipe();
            win_print_new(SITE_STR(0), 2, 0);
            win_print_new(SITE_STR(15), 0, 2);
            if (input_line(frame_line, 0, 3, 16) == -1)
                return;
            for (n = 0; n != 20; n++) {
                if (strcmpi(nth_string(pk, n), frame_line) == 0) {
                    win_print_new(nth_string(pve, n), 0, 5);
                    win_print_new(SITE_STR(16), 0, 4);
                    break;
                }
            }
            if (n == 20)
                win_print_new(SITE_STR(17), 0, 4);
            wait_release();
        }
    }
    case 30: {
        int cost;
        int pickg;
        unsigned char *po;
        unsigned char *item;

        if (a == 0) {
            clear_regions();
            add_key_region(8, 6, 24, 10, 0x58);
            if (tries == 0)
                add_key_region(8, 7, 24, 1, 0x54);
            add_key_region(8, 8, 24, 2, 0x46);
            if ((pickg = wait_menu_event(0)) == 10)
                return;
            win_wipe();
            win_print_new(SITE_STR(0), 4, 0);
            cost = pickg == 1 ? 10 : 150;
            if (drain_timer - cost < 0) {
                win_print_new(SITE_STR(9), 1, 6);
                wait_release();
                return;
            }
            drain_timer -= cost;
            menu_pick = pickg - 1;
            say_tbl[0] = 1;
            n_choices = 6;
            win_print_new(SITE_STR(8), 4, 0);
            wait_release();
        } else {
            po = c + script_base;
            if (b == 0) {
                if (rank == 8)
                    goto try;
                else {
                    a = 0x27;
                    goto fail;
                }
            } else {
                if (menu_pick == 1)
                    goto try;
                else if (tries) {
                    a = 0x28;
                    goto fail;
                }
            }
        try:
            win_print_new(SITE_STR(14), 5, 2);
            if ((item = next_thing(1)) == 0) {
                a = 15;
        fail:
                win_print_new(SITE_STR(a), 0, 4);
                wait_release();
                return;
            }
            if (*item != 0x18) {
                a = 15;
                goto fail;
            }
            win_wipe();
            win_print_new(SITE_STR(0), 4, 0);
            if (b)
                a = rank + 0x1d;
            else
                a = 0x26;
            win_print_new(SITE_STR(a), 7, 2);
            win_print_new(SITE_STR(16), 0x14, 2);
            win_print_new(SITE_STR(17), 0xb, 4);
            tries++;
            delay(40);
            a = (unsigned char)rand();
            if (rank >= 2 || po[rank] < a) {
                win_print_new(SITE_STR(19), 0xb, 6);
                wait_release();
                return;
            }
            win_print_new(SITE_STR(18), 0, 6);
            if (rank != 8)
                rank++;
            win_print_new(SITE_STR(rank + 20), 0xc, 7);
            drain_timer += rank * 100 + 150;
            sprintf(frame_line, fmt_cost, rank * 100 + 150);
            win_print_new(frame_line, 0xf, 8);
            wait_release();
            return;
        }
        break;
    }
    case 31:
        anim_set(a, b);
        break;
    case 32:
        room_pic(a);
        break;
    default:
        printf(msg_bad_site);
        wait_release();
        quit_game();
    }
}

/* Is there an entry of kind 1 in the inventory list? */
int inv_check(void)
{
    char *p;
    char c;

    for (p = inv_list; (c = *p) != 0; p++)
        if (c == 1)
            return 1;
    return 0;
}

/* Is there an entry of kind 2 in the inventory list? */
int inv_check2(void)
{
    char *p;
    char c;

    for (p = inv_list; (c = *p) != 0; p++)
        if (c == 2)
            return 1;
    return 0;
}

/* Let the player type up to len characters into buf at x, y. */
void type_line(char *buf, int x, int y, int len)
{
    int kc;
    int n;

    memset(buf, ' ', len);
    buf[len + 1] = 0;
    buf[0] = '<';
    n = 0;
    do {
        draw_lines(buf, x, y, 1);
        update_mouse();
        if ((kc = poll_input()) != 0) {
            kc &= 0xff;
            if (is_text_char(kc) || kc == ' ' || kc == '/') {
                if (n != len) {
                    buf[n++] = kc;
                    buf[n] = '<';
                }
            } else if (kc == 8 && n != 0) {
                buf[n] = ' ';
                n--;
                buf[n] = '<';
            }
        }
    } while (kc != 0xd);
    buf[n] = 0;
}

int is_text_char(int c)
{
    if (c >= '0' && c <= '9')
        return 1;
    if (c >= 'a' && c <= 'z')
        return 1;
    if (c >= 'A' && c <= 'Z')
        return 1;
    return 0;
}

/* Which of the n strings at p is the word the player typed?  n if none. */
int find_word(char *p, int n)
{
    int i;

    for (i = 0; i != n; i++) {
        if (strnicmp(p, link_buf, 255) == 0)
            return i;
        while (*p++)
            ;
    }
    return n;
}

/* Ask for a name (mode 0) and a block of text, then look for a key word
   from keys in the name and a word from words in the text.  In mode 0 the
   result is returned; otherwise it sets search_rank from where the word
   was found. */
int search_text(char *keys, char *words, int mode)
{
    int n;
    char body[400];
    int keyd;
    int found;
    char *pl;
    char word[40];

    found = 0;
    if (mode == 0) {
        win_print_new(msg_search_date, 0, 2);
        win_print_new(date_string(clock_day), 6, 2);
        if (input_line(word, 6, 3, 12) == -1)
            goto done;
    } else
        win_print_new(msg_search_body, 0, 2);
    memset(body, ' ', 400);
    input_text(body, 0, 6, 0x26, 6, 0x1b, 1);
    if (mode == 0)
        win_print_new(msg_search_ask0, 7, 15);
    else
        win_print_new(msg_search_ask1, 7, 15);
    for (;;) {
        if ((keyd = poll_input()) == 0)
            continue;
        keyd = tolower(keyd & 0xff);
        if (keyd == 'y' || keyd == 'n')
            break;
    }
    if (keyd == 'n')
        goto done;
    strupr(word);
    n = 0;
    pl = keys;
    while (*pl != -1) {
        if (strstr(pl, word)) {
            found = 1;
            break;
        }
        while (*pl++)
            ;
    }
    if (mode == 1)
        found = 1;
    strupr(body);
    if (found) {
        found = 0;
        pl = words;
        while (*pl != -1) {
            if (strstr(body, pl)) {
                found = 1;
                break;
            }
            while (*pl++)
                ;
            n++;
        }
    }
done:
    if (mode) {
        if (found) {
            if (n < 6)
                n = 1;
            else if (n < 9)
                n = 2;
            else
                n = 3;
        } else
            n = 0;
        search_rank = n;
        return 0;
    } else
        return found;
}

/* A two-line menu for selling a stock of two kinds of thing. */
void trade_menu(void)
{
    unsigned char *p;
    int i;

    clear_regions();
    add_key_region(0x11, 15, 4, 10, 0x78);
    add_key_region(0, 4, 0x26, 0, 0x31);
    add_key_region(0, 5, 0x26, 1, 0x32);
    for (;;) {
        win_wipe();
        script_line(0, 9, 0, 1);
        script_line(13, 0, 2, 1);
        script_line(14, 0, 4, 1);
        script_line(10, 0, 3, 1);
        script_line(10, 0, 6, 1);
        win_print_new(msg_trade, 0x11, 15);
        for (p = trade_stock, i = 0; i != 2; i++, p++) {
            sprintf(frame_line, fmt_trade_n, *p);
            win_print_new(frame_line, 0x1c, i + 4);
            sprintf(frame_line, fmt_trade_price, trade_price[i]);
            win_print_new(frame_line, 0x21, i + 4);
        }
        if ((i = wait_menu_event(0)) == 10)
            return;
        if (next_room == 6 && count_items(0) == 0x20)
            goto fail;
        p = trade_stock;
        if (trade_stock[i] == 0)
            goto fail;
        p[i]--;
        trade_total += trade_price[i];
        trade_flag = 0;
        if (next_room == 6)
            add_item(trade_item[i], 1, 0, 0);
        else {
            p = trade_held;
            trade_held[i]++;
        }
        sound_event(11);
        continue;
    fail:
        sound_event(6);
    }
}

/* Show what is owed and let the player pay all of it or some of it. */
void settle_menu(int n)
{
    clear_regions();
    add_key_region(12, 8, 4, 0, 0x78);
    add_key_region(0x12, 8, 8, 1, 0x70);
    if (n == 3)
        add_key_region(0, 5, 0x26, 2, 0x6f);
    for (;;) {
        update_timers();
        sprintf(frame_line, fmt_settle_total, trade_total);
        win_print_new(frame_line, 0x19, 4);
        sprintf(frame_line, fmt_settle_paid, trade_paid);
        win_print_new(frame_line, 0x18, 5);
        if ((n = trade_total - trade_paid) == 0)
            trade_flag = clock_day + 1;
        else
            trade_flag = 0;
        sprintf(frame_line, fmt_settle_due, n);
        win_print_new(frame_line, 0x19, 6);
        switch (n = wait_menu_event(0)) {
        case 0:
            return;
        case 1:
            n = trade_total - trade_paid;
            if (trade_flag != 0 || drain_timer - n < 0)
                sound_event(6);
            else {
                drain_timer -= n;
                trade_paid = trade_total;
                sound_event(11);
            }
            break;
        case 2:
            if (input_line(frame_line, 0x1a, 5, 5) != -1 && is_number(frame_line)
                && (n = atoi(frame_line), n <= trade_total)) {
                trade_paid = n;
                sound_event(11);
                break;
            }
            sound_event(6);
            break;
        }
    }
}

/* Is s all digits? */
int is_number(char *s)
{
    char c;

    while ((c = *s) != 0) {
        if (c > '9' || c < '0')
            return 0;
        s++;
    }
    return 1;
}

/* Open an account with at least 1000 of the player's money. */
void bank_open(void)
{
    i32 amt;

    if (input_line(frame_line, 0, 5, 8) == -1)
        goto bad;
    if (!is_number(frame_line))
        goto bad;
    amt = atol(frame_line);
    if (drain_timer - amt < 0)
        goto bad;
    if (amt < 1000)
        goto bad;
    drain_timer -= amt;
    xfer_total += amt;
    msg_flag1 = 2;
    site_result = 0;
    return;
bad:
    site_result = 1;
}

/* Show the money held and the money in the account. */
void bank_show(void)
{
    ((void (*)())win_blank_line)(9, 3);
    sprintf(frame_line, fmt_bank_cash, drain_timer);
    win_print_new(frame_line, 9, 3);
    sprintf(frame_line, fmt_bank_saved, xfer_total);
    win_print_new(frame_line, 0x1c, 3);
}

void acct_withdraw(void)
{
    i32 amt;

    if (input_line(frame_line, 0, 6, 8) == -1)
        return;
    if (!is_number(frame_line))
        return;
    amt = atol(frame_line);
    if (amt > xfer_total)
        return;
    xfer_total -= amt;
    drain_timer += amt;
}

void acct_deposit(void)
{
    i32 amt;

    if (input_line(frame_line, 0, 6, 8) == -1)
        return;
    if (!is_number(frame_line))
        return;
    amt = atol(frame_line);
    if (amt > drain_timer)
        return;
    xfer_total += amt;
    drain_timer -= amt;
}

/* Show string n of text resource number res, keeping the text buffer. */
void show_res_text(int n, int res)
{
    char *ps;
    char name[16];

    far_memcpy(text_save, (char FAR *)text_lines, 2000);
    sprintf(name, fmt_res_name, res);
    load_resource(name, (char FAR *)text_lines);
    ps = nth_string(text_lines, n);
    win_print_at(ps, 0, 15);
    wait_release();
    far_memcpy((char FAR *)text_lines, text_save, 2000);
}

void list_header_a(int a, int b)
{
    list_header(a, b, msg_list_a);
}

void list_line_a(int n, int row)
{
    list_line(n, row, 0);
}

void list_header_b(int a, int b)
{
    list_header(a, b, msg_list_b);
}

void list_line_b(int n, int row)
{
    list_line(n, row, 1);
}

/* Start a list page: an exit key, a "more" key when there are more
   lines than fit, and a title. */
void list_header(int a, int b, char *title)
{
    win_wipe();
    clear_regions();
    add_key_region(8, 5, 4, 10, 0x78);
    win_print_new(msg_list_exit, 8, 5);
    if (b > a) {
        add_key_region(13, 5, 4, 11, 0x6d);
        win_print_new(msg_list_more, 13, 5);
    }
    win_print_new(title, 10, 0);
}

/* Print entry n of the inventory at row, skipping empty entries. */
void list_line(int n, int row, int mode)
{
    char *p;
    char c;

    for (p = inv_entries; *p == -1; p += 4)
        ;
    for (; n != 0; n--) {
        p += 4;
        for (; *p == -1; p += 4)
            ;
    }
    c = p[2] ? '-' : ' ';
    if (mode == 0)
        sprintf(frame_line, fmt_inv_line, c, item_name(*p), p[1]);
    else
        sprintf(frame_line, fmt_inv_item, c, item_name(*p));
    win_print_new(frame_line, 3, row);
}

/* Let the player pick something from the deck (which != 0) or from the
   items carried.  Returns the chosen entry or 0. */
char *next_thing(int which)
{
    int n;
    char *p;

    open_win(6, 6, 16, 24, 6, ice_win);
    if (which) {
        inv_entries = deck_slots;
        n = choose(4, count_items(which), list_header_a, list_line_a, 0, 1, 24);
    } else {
        inv_entries = items;
        n = choose(4, count_items(which), list_header_b, list_line_b, 0, 1, 24);
    }
    if (n != -1) {
        for (p = inv_entries; *p == -1; p += 4)
            ;
        for (; n != 0; n--) {
            p += 4;
            for (; *p == -1; p += 4)
                ;
        }
        close_win();
        return p;
    }
    close_win();
    return 0;
}

/* Set up the room's animations from the loaded animation block, or stop
   them all when n is -1. */
void anim_start(int n)
{
    int i;
    i16 FAR *fp;
    struct anim *a;

    if (n == -1) {
        anim_count = 0;
        return;
    }
    for (i = 3; i >= 0; i--)
        anim_state[i] = 0;
    fp = anim_data;
    anim_count = *fp++;
    for (i = 0, a = anims; i != anim_count; i++, a++) {
        a->n = fp[1];
        a->data = (struct frame FAR *)(fp + 2);
        a->end = a->data + a->n;
        a->wait = a->data->delay;
        a->t = 0;
#ifdef PLAT_DOS
        (char FAR *)fp += *fp + 2;     /* MSC 5: a cast as an lvalue */
#else
        fp = (i16 FAR *)((char FAR *)fp + *fp + 2);
#endif
    }
    anim_delay = 8;
}

void anim_set(int i, int v)
{
    anim_state[i] = v;
    anim_delay = 8;
}

/* Advance each running animation by a tick. */
void anim_tick(void)
{
    int m;
    int i;
    struct anim *a;

    if (anim_delay == 0) {
        if (bios_ticks() == anim_last)
            return;
    } else
        anim_delay--;
    anim_last = bios_ticks();
    for (i = 0, a = anims; i != anim_count; i++, a++) {
        if ((m = anim_state[i] & 0xc000) == 0xc000)
            continue;
        if (a->wait-- <= 0) {
            anim_draw((char FAR *)a->end + a->data[a->t].ofs);
            if (++a->t == a->n) {
                a->t = 0;
                if (m == 0x8000)
                    anim_state[i] = 0xc000;
                if (m == 0x4000)
                    a->t = anim_state[i] & 0x3fff;
            }
            a->wait = a->data[a->t].delay;
        }
    }
}

/* XOR one animation picture into the room picture and show it.  g holds
   x, y, width, height and then the packed picture. */
void anim_draw(unsigned char FAR *g)
{
    unsigned char FAR *dst;
    int colsi;
    int rows;
    unsigned char FAR *src;
    int skip;

    unpack_pic(win_default_buf, g + 4, g[2] * g[3]);
    src = win_default_buf;
    dst = &room_frame[g[1] * 152 + g[0] - 1212];
    skip = 152 - g[2];
    for (rows = g[3]; rows != 0; rows--) {
        for (colsi = g[2]; colsi != 0; colsi--)
            *dst++ ^= *src++;
        dst += skip;
    }
    show_rect_pic(g[0] * 2, g[1], (g[2] + g[0]) * 2 - 1, g[3] + g[1]);
}

/* Build translation table n (512 bytes) for the CGA and EGA modes: each
   byte value maps to a byte made of two looked-up nibbles. */
void load_bank(int n)
{
    int k;
    char *pk;
    char ch;
    char *dst;
    int i;
    unsigned char *pal;
    unsigned char *map;

    if (video_mode > 1)
        return;
    dst = &xlat_tbl[n << 9];
    if (video_mode == 0) {
        pal = nib_tbl0;
        map = nib_idx0;
    } else {
        pal = nib_tbl1;
        map = nib_idx1;
    }
    pk = dst;
    for (i = 0; i != 16; i++)
        for (k = 0; k != 16; k++) {
            ch = pal[map[i] * 2] & 0xf0;
            ch |= pal[map[k] * 2] & 0x0f;
            *pk++ = ch;
        }
    pal++;
    for (i = 0; i != 16; i++)
        for (k = 0; k != 16; k++) {
            ch = pal[map[i] * 2] & 0xf0;
            ch |= pal[map[k] * 2] & 0x0f;
            *pk++ = ch;
        }
}
