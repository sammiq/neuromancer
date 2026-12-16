/* cflags: /Zi */
#include "port.h"
/* items.c: using items from the inventory, in C for ports (on DOS this is
 * assembly, src/dos/items.asm, which these follow step for step). */

#ifndef PLAT_DOS

struct item {
    char id;                    /* 0xff: none */
    char data[3];               /* data[1]: the chance of failing, of 256 */
};

extern void close_window(void);
extern int confirm(void);
extern void link_connect(char *);
/* items.asm passes it three arguments: mode is the next word on the stack,
 * which matters only in a type 5 panel; these pass what it would find */
extern void draw_lines(char *text, int x, int y, int mode);
extern int inv_check2(void);
extern void jack_in(void);
extern void open_window(int type, int nlines);
extern void panel_blank(int);
extern int pick_item(int, int);
extern void wait_release(void);
extern void show_password(void);
extern void ice_c2ba(char *), ice_c824(char *), ice_c3e0(char *),
            ice_c489(char *), ice_c633(char *), ice_c9cf(char *),
            ice_caf2(char *), ice_cb6b(char *), ice_cbd3(char *),
            ice_cc5e(char *);
extern void ice_c68c(void), ice_cbe3(void), ice_cc5d(void);

extern i16 cur_index;
extern char cur_item;
extern unsigned char deck_slots[];
extern char in_cyber;
extern unsigned char item_flags[];
extern u16 item_msgs[];         /* DS offsets of the messages */
extern unsigned char levels[];
extern i16 menu_lock;
extern char panel_flag;
extern signed char target_mode;
extern char toggle_flag;
extern char txt_erase[];
extern char use_class;
extern char use_kind;

int use_item(struct item *it);
int inv_use(void);

/* Show item_msgs[n] in the panel and wait for a click or key. */
static void item_message(int n)
{
    panel_blank(1);
    draw_lines(DS_PTR(item_msgs[n]), 8, 0x10, 1);     /* a return address */
    wait_release();
}

/* use_handlers: items whose item_flags have bit 7 set */
static int use_on_target(struct item *it, int mode)
{
    (void)it;
    target_mode = (signed char)mode;
    close_window();
    return inv_use();
}

/* used up: clears the matching entry of levels */
static int use_consumable(struct item *it, int mode)
{
    unsigned char id = (unsigned char)it->id;

    (void)mode;
    it->id = (char)0xff;
    levels[(unsigned char)(id - 0x43)] = 0;
    item_message(8);
    return 0;
}

/* switches toggle_flag, saying which way */
static int toggle_item(struct item *it, int mode)
{
    (void)it;
    (void)mode;
    toggle_flag ^= 1;
    item_message(toggle_flag + 6);
    return 0;
}

static int (*const use_handlers[])(struct item *, int) = {
    use_on_target, use_consumable, toggle_item
};

/* software (in cyberspace) and cyberspace items: called with the item */
static void ice_c68c_item(char *p) { (void)p; ice_c68c(); }
static void show_password_item(char *p) { (void)p; show_password(); }
static void ice_cbe3_item(char *p) { (void)p; ice_cbe3(); }
static void ice_cc5d_item(char *p) { (void)p; ice_cc5d(); }

static void (*const soft_handlers[])(char *) = {
    ice_c2ba, ice_c824, ice_c3e0, ice_c489, ice_c633, ice_c9cf, ice_caf2,
    ice_cb6b, ice_cbd3, ice_cc5e, ice_c68c_item, ice_c68c_item, ice_c2ba
};

static void (*const cyber_handlers[])(char *) = {
    show_password_item, ice_cbe3_item, ice_cc5d_item
};

/* Close the inventory and run a handler on the item.  On DOS the item,
 * pushed as the argument, is popped into ax: so the result is nonzero. */
static int run_handler(void (*fn)(char *), struct item *it)
{
    close_window();
    fn((char *)it);
    return 1;
}

/* Try to use the item; returns nonzero if the inventory should close.
 * item_flags[id]: bit 7 selects one of the use_handlers by the low nibble;
 * else bits 4-5 are the class (0 link, 10h cyberspace, 20h software) and
 * the low nibble the kind.  Each use first beats rand() against data[1]. */
int use_item(struct item *it)
{
    unsigned flags;

    if (cur_item == 0x7f || (flags = item_flags[(unsigned char)it->id]) == 0xff) {
        item_message(0);
        return 0;
    }
    if ((rand() & 0xff) < (unsigned char)it->data[1]) {
        if (flags & 0xc0) {
            item_message(1);
            return 0;
        }
        item_message(2);
        close_window();
        return 1;
    }
    use_kind = (char)(flags & 0x0f);
    use_class = (char)(flags & 0x30);
    if (flags & 0x80) {
        /* Kinds 3-5 (only on ids 38h, 39h, 66h, which name no item) run
         * past use_handlers on DOS, into the start of soft_handlers, with
         * a stray stack word for the item: here they get the item. */
        if ((unsigned char)use_kind >= 3) {
            soft_handlers[(unsigned char)use_kind - 3]((char *)it);
            return 0;
        }
        return use_handlers[(unsigned char)use_kind](it, (flags << 1) & 0xff);
    }

    switch (use_class) {
    case 0x10:                                  /* cyberspace */
        if ((unsigned char)it->id == 0x18) {
            item_message(0);
            close_window();
            return 1;
        }
        if (menu_lock == 0) {
            item_message(5);
            close_window();
            return 1;
        }
        return run_handler(cyber_handlers[(unsigned char)use_kind], it);
    case 0x20:                                  /* software */
        if (in_cyber != 1) {
            item_message(4);
            close_window();
            return 1;
        }
        return run_handler(soft_handlers[(unsigned char)use_kind], it);
    }

    /* links and decks */
    if (use_kind != 0 && target_mode >= 0) {
        item_message(0);
        close_window();
        return 1;
    }
    if (!inv_check2()) {
        item_message(3);
        close_window();
        return 1;
    }
    close_window();
    if (panel_flag)
        return 0;
    if (use_kind != 0) {
        jack_in();
        return 1;
    }
    in_cyber = 2;
    panel_flag++;
    link_connect((char *)it);
    panel_flag--;
    return 1;
}

/* Pick an item from the deck and use it. */
int inv_use(void)
{
    open_window(3, 0);
    if ((pick_item(4, 1) & 0xff) == 0xff) {
        close_window();
        return 1;
    }
    return use_item((struct item *)&deck_slots[cur_index * 4]);
}

/* Pick pieces of software to erase, asking each time. */
void erase_soft(void)
{
    int r, ok;
    char saved;

    while (((r = pick_item(4, 1)) & 0xff) != 0xff) {
        saved = cur_item;
        cur_item = (char)r;
        panel_blank(1);
        draw_lines(txt_erase, 0x48, 8, saved);
        ok = confirm();
        cur_item = saved;
        if (ok)
            deck_slots[cur_index * 4] = 0xff;
    }
}

#endif
