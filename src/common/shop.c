/* cflags: /Zi */
#include "port.h"
/* Buying from stock lists in a window: CS:74AA-7E62 (a whole original
 * source file, ending at a nop pad).  Some calls pass char arguments
 * unwidened and others widen them, so item_name and add_item are
 * declared without prototypes at file scope and with them inside shop
 * and show_stock.
 * Names are provisional; the odd local names give the original frame
 * layout (MSC 5.0 orders locals by a hash of their names).  Text is the
 * game's own, referred to by address. */

extern void open_win(int, int, int, int, int, char FAR *);
extern void close_win(void);
extern void win_wipe(void);
extern void clear_regions(void);
extern void win_print_new(char *, int, int);
extern int wait_menu_event(int);
extern void FAR sound_event(int);
#ifdef PLAT_DOS
extern char *item_name();       /* no prototype: see above */
#else
extern char *item_name(char);
#endif
#ifdef PLAT_DOS
extern int sprintf();
extern char *memcpy(char *, char *, unsigned);
#endif
extern void add_key_region(int, int, int, int, int);
void show_cash(void);
void upgrade_regions(void);
void show_upgrades(i16 *, int);
int upgrade_owned(int);
void set_upgrade(int, int);
char *nth_string(char *, int);
int show_levels(unsigned char *, int, int);
#ifdef PLAT_DOS
extern char *strcpy(char *, char *);
#endif

extern i32 drain_timer;
extern char shop_title[];
extern char shop_more[];
extern char shop_exit[];
extern char stock_fmt0[];
extern char stock_fmt1[];
extern char buy_title[];
extern char buy_more[];
extern char buy_exit[];
extern char sell_title[];
extern char sell_more[];
extern char sell_exit[];
extern i16 upgrade_price0[20];
extern i16 upgrade_price1[20];
extern i16 upgrade_resale[20];
extern i16 upgrade_value[20];
extern i16 upgrade_total;
extern unsigned char upgrade_bits[];
extern char upgrade_names[];
extern char upgrade_fmt[];
extern char upgrade_blank[];
extern char upgrade_price_fmt[];
extern char cash_fmt[];
extern char level_title[];
extern char level_more[];
extern char level_exit[];
extern char level_fmt[];
extern char level_price_fmt[];
extern char frame_line[];
extern void win_blank_line(int);
extern char levels[];
DOS_LAYOUT_BEGIN
struct region {
    i16 x0, y0, x1, y1;
    i16 value;
    i16 key;
};
DOS_LAYOUT_END

int show_stock(unsigned char *, int, int);

/* Offer the stock (a count, then 6-byte entries: item, two data bytes and
 * a 3-byte price).  tries purchases may be attempted, -1 for any number.
 * Nonzero if anything was bought. */
int shop(int tries, unsigned char *stock)
{
    extern int add_item(int, int, char, int);
    i32 pricek;
    i32 *ppo;
    int topl;
    int counte;
    int next;
    int boughtb;
    int choice;
    unsigned char *list;
    unsigned char *e;

    boughtb = 0;
    counte = *stock + 1;
    list = stock + 1;
    open_win(6, 4, 16, 32, 6, (char FAR *)0);
    topl = 0;
    while (tries) {
        win_wipe();
        clear_regions();
        win_print_new(shop_title, 0, 0);
        if (counte > 4) {
            win_print_new(shop_more, 15, 5);
            add_key_region(15, 5, 4, 11, 'm');
        }
        win_print_new(shop_exit, 10, 5);
        add_key_region(10, 5, 4, 10, 'x');
        show_cash();
        next = show_stock(list, topl, counte);
        choice = wait_menu_event(0);
        switch (choice) {
        case 10:
            close_win();
            return boughtb;
        case 11:
            topl = next;
            break;
        default:
            if (tries == -1 || tries) {
                e = list + (topl + choice) * 6;
                ppo = (i32 *)(e + 3);
                pricek = *ppo & 0xffffffL;
                if (pricek <= drain_timer) {
                    if (add_item(e[0], 1, e[1], e[2])) {
                        drain_timer -= pricek;
                        boughtb = 1;
                        sound_event(11);
                    } else
                        goto fail;
                } else {
fail:
                    sound_event(6);
                    if (tries != -1) {
                        close_win();
                        return boughtb;
                    }
                }
            }
            if (tries != -1)
                tries--;
            break;
        }
    }
    close_win();
    return boughtb;
}

/* Show up to four stock entries from top; the top of the next page. */
int show_stock(unsigned char *list, int top, int count)
{
    extern char *item_name(char);
    unsigned char ida;
    i32 pricej;
    int ie;
    char linee[40];
    int n;

    n = (count - top > 4) ? 4 : count - top;
    list += top * 6;
    for (ie = 0; ie != n; ie++) {
        memcpy((char *)&pricej, (char *)(list + 3), 4);
        *((char *)&pricej + 3) = 0;
        if ((ida = *list) <= 0x1c)
            sprintf(linee, stock_fmt0, ie + 1, item_name(ida), list[1], pricej);
        else
            sprintf(linee, stock_fmt1, ie + 1, item_name(*list), list[1], pricej);
        win_print_new(linee, 0, ie + 1);
        add_key_region(0, ie + 1, 32, ie, ie + '1');
        list += 6;
    }
    top += n;
    if (top >= count)
        top = 0;
    return top;
}

/* Buy upgrades, four to a page from one of two price lists.  Nonzero if
 * anything was bought. */
int buy_upgrades(int kind)
{
    int boughtb;
    int topi;
    i16 *pricese;
    int choice;

    boughtb = 0;
    open_win(6, 1, 17, 28, 6, (char FAR *)0);
    win_print_new(buy_title, 0, 0);
    win_print_new(buy_more, 14, 5);
    win_print_new(buy_exit, 9, 5);
    upgrade_regions();
    pricese = kind ? upgrade_price1 : upgrade_price0;
    topi = 0;
    for (;;) {
        show_cash();
        show_upgrades(pricese, topi);
        switch (choice = wait_menu_event(0)) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (!upgrade_owned(topi + choice)) {
                if (drain_timer - pricese[topi + choice] >= 0) {
                    set_upgrade(topi + choice, 0);
                    upgrade_total += upgrade_value[topi + choice];
                    drain_timer -= pricese[topi + choice];
                    boughtb = 1;
                    sound_event(11);
                } else
                    sound_event(6);
            } else
                sound_event(6);
            break;
        case 10:
            topi += 4;
            if (topi == 20)
                topi = 0;
            break;
        case 11:
            close_win();
            return boughtb;
        }
    }
}

/* Sell upgrades back.  Nonzero if anything was sold. */
int sell_upgrades(void)
{
    int topi;
    int choice;
    int bought;

    bought = 0;
    open_win(6, 1, 17, 28, 6, (char FAR *)0);
    win_print_new(sell_title, 0, 0);
    win_print_new(sell_more, 14, 5);
    win_print_new(sell_exit, 9, 5);
    upgrade_regions();
    topi = 0;
    for (;;) {
        show_cash();
        show_upgrades(upgrade_resale, topi);
        switch (choice = wait_menu_event(0)) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (upgrade_owned(topi + choice)) {
                set_upgrade(topi + choice, 1);
                upgrade_total -= upgrade_value[topi + choice];
                drain_timer += upgrade_resale[topi + choice];
                bought = 1;
                sound_event(11);
            } else
                sound_event(6);
            break;
        case 10:
            topi += 4;
            if (topi == 20)
                topi = 0;
            break;
        case 11:
            close_win();
            return bought;
        }
    }
}

/* Show four upgrades from n with their prices; '-' marks one owned. */
void show_upgrades(i16 *prices, int n)
{
    int j;
    int i;
    char line[30];

    for (i = 0; i != 4; i++, n++) {
        sprintf(line, upgrade_fmt, upgrade_blank);
        if (!upgrade_owned(n))
            line[2] = '-';
        strcpy(&line[3], nth_string(upgrade_names, n));
        line[0] = i + '1';
        sprintf(&line[23], upgrade_price_fmt, prices[n]);
        for (j = 0; j != 28; j++)
            if (line[j] == 0)
                line[j] = ' ';
        line[29] = 0;
        win_print_new(line, 0, i + 1);
    }
}

void upgrade_regions(void)
{
    struct region rg;
    int i;

    add_key_region(9, 5, 4, 11, 'x');
    add_key_region(14, 5, 4, 10, 'm');
    rg.x0 = 3;
    rg.x1 = 25;
    for (i = 0; i != 4; i++)
        add_key_region(3, i + 1, 25, i, i + '1');
}

/* Upgrades still on offer have their bit set in upgrade_bits. */
int upgrade_owned(int n)
{
    return !((0x80 >> (n & 7)) & upgrade_bits[n >> 3]);
}

void set_upgrade(int n, int v)
{
    int notmask;

    notmask = (0x80 >> (n & 7)) ^ 0xff;
    if (v)
        v = 0x80 >> (n & 7);
    upgrade_bits[n >> 3] = notmask & upgrade_bits[n >> 3] | v;
}

void show_cash(void)
{
    char buf[16];

    sprintf(buf, cash_fmt, drain_timer);
    win_print_new(buf, 20, 0);
}

/* The n'th of a run of strings. */
char *nth_string(char *p, int n)
{
    int i;

    for (i = 0; i != n; i++)
        while (*p++)
            ;
    return p;
}

/* Buy levels: the stock is a count, then 4-byte entries (what, highest
 * level on sale, 2-byte price).  Nonzero if anything was bought. */
int buy_levels(unsigned char *stock)
{
    int next;
    int topi;
    unsigned char countb;
    int boughtb;
    int choice;
    unsigned char *eg;
    unsigned char *list;

    boughtb = 0;
    countb = *stock++ + 1;
    list = stock;
    open_win(6, 1, 17, 28, 6, (char FAR *)0);
    win_print_new(level_title, 0, 0);
    topi = 0;
    for (;;) {
        clear_regions();
        if (countb > 4) {
            win_print_new(level_more, 14, 5);
            add_key_region(14, 5, 4, 11, 'm');
        }
        win_print_new(level_exit, 9, 5);
        add_key_region(9, 5, 4, 10, 'x');
        show_cash();
        next = show_levels(list, topi, countb);
        switch (choice = wait_menu_event(0)) {
        case 10:
            goto done;
        case 11:
            if ((topi += next) == countb)
                topi = 0;
            break;
        default:
            eg = list + (topi + choice) * 4;
            choice = *eg - 0x43;
            if (levels[choice] >= 0 && (unsigned char)levels[choice] < eg[1]
                && *(u16 *)(eg + 2) < (u32)drain_timer) {
                drain_timer -= *(u16 *)(eg + 2);
                levels[choice]++;
                sound_event(11);
                boughtb = 1;
                continue;
            }
            sound_event(6);
            break;
        }
    }
done:
    close_win();
    return boughtb;
}

/* Show up to four entries of a level stock from top, blanking the rest
 * of the lines; how many were shown. */
int show_levels(unsigned char *list, int top, int count)
{
    int ie;
    int n;

    n = (count - top > 4) ? 4 : count - top;
    list += top * 4;
    for (ie = 0; ie != n; ie++, list += 4) {
        win_blank_line(ie + 1);
        sprintf(frame_line, level_fmt, ie + 1, item_name(*list));
        win_print_new(frame_line, 0, ie + 1);
        sprintf(frame_line, level_price_fmt, *(i16 *)(list + 2));
        win_print_new(frame_line, 20, ie + 1);
        add_key_region(0, ie + 1, 28, ie, ie + '1');
    }
    while (ie != 4) {
        win_blank_line(ie + 1);
        ie++;
    }
    return n;
}
