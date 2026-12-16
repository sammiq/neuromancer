/* cflags: /Zi */
#include "port.h"
/* scripts.c: the 8086 code carried by the room blocks (Rn.BIH) and the
 * site scripts (DBn.BIH), in C.  Ports only: on DOS the game calls that
 * code where it lies in the block.
 *
 * A room block's code runs on entering the room, every tick of the main
 * loop and on leaving (header words 4-6), and where an object script's op
 * 22 calls it; a site's code where its script's op 3 calls it.  The code
 * finds its own block, reaches the game's state through the block header's
 * DS offset of link_state, and asks the game to act by far calls to
 * site_handler (the header's far pointer), all of which this file does
 * directly.
 *
 * Each routine is known by its offset in the block and a checksum of the
 * bytes it runs (the table at the end, made by
 * tools/scripts/script_table.py from your own resources).  script_call
 * runs the C version of the code at an offset when the block holds that
 * code, and otherwise runs the block's own bytes in the 8086 interpreter
 * (cpu8086.c), as it does for everything if NEURO_EMULATE_SCRIPTS is set.
 * tools/test_scripts.sh compares the two.  Nothing of the game is here:
 * text and tables stay in the blocks, referred to by offset.
 *
 * Names: rN_enter, rN_tick, rN_leave and rN_XXXX (object script call at
 * XXXX) for room N's block; dbN_XXXX for site N's; a routine shared by
 * several blocks is named after the first.  The state is addressed by
 * name where a variable of the game's own starts there, else by its offset
 * from link_state (the variable it lies in, if named, in a comment). */

#ifndef PLAT_DOS

typedef unsigned char u8;

extern void site_handler(int cmd, unsigned a, int b, int c, int d);
extern void delay(int);

extern unsigned char link_state[];
extern char give_flag;
extern i16 give_id;
extern i32 give_amount;
extern i16 clock_minutes;
extern unsigned char clock_day;
extern char cur_soft;
extern char cyber_direct;
extern unsigned char text_num;
extern i16 rec_state;
extern unsigned char clock_flag;
extern i16 player_dead;
extern i16 have_text;
extern char rec_flag;
extern i16 clock_counter;
extern char search_rank;
extern unsigned char trade_held[];
extern i16 health_drain;
extern i32 drain_timer;
extern i16 say_tbl[];
extern i16 site_result;
extern unsigned char upgrade_bits[];
extern i16 upgrade_total;
extern i16 health;

/* the state: link_state and what follows it */
#define ST8(o)      (link_state[o])
#define ST16(o)     (*(u16 *)(link_state + (o)))
/* any DS address (16 bits, as the 8086 code's), and the block */
#define DS8(o)      (*(unsigned char *)DS_PTR(o))
#define DS16(o)     (*(u16 *)DS_PTR(o))
#define BLK16(o)    (*(u16 *)(blk + (o)))
#define BLK_OFF(o)  ((u16)(DS_OFF(blk) + (o)))

/* A routine: its entry's offset in the block, the bytes it runs
   ((start, length) pairs, then 0) and their checksum, its C version. */
struct native {
    u16 off;
    const u16 *span;
    u32 sum;
    void (*fn)(unsigned char *blk);
};

/* site_handler's commands (roomcode.c) */
enum {
    SC_CLEAR_SLOTS, SC_SHOP, SC_HAS_ITEM, SC_REMOVE_ITEM, SC_SAY,
    SC_FIND_WORD, SC_LINE, SC_WAIT, SC_SELL_UPGRADES, SC_BUY_UPGRADES,
    SC_ADD_ITEM, SC_COUNT_ITEMS, SC_SAY2, SC_BUY_LEVELS, SC_LEVEL_UP,
    SC_SEARCH, SC_TRADE, SC_SETTLE, SC_BANK_OPEN, SC_BANK_SHOW,
    SC_WITHDRAW, SC_DEPOSIT, SC_RES_TEXT, SC_PASSWORD, SC_SHOW_AMOUNT,
    SC_ASK_AMOUNT, SC_PAY_AMOUNT, SC_BONUS, SC_PRICES, SC_LOOKUP,
    SC_RANK, SC_ANIM, SC_ROOM_PIC
};

/* A far call to site_handler: its words as the 8086 pushed them.  The
   code reads site_result (in AX on return, see cpu8086.c) after the
   commands that set it. */
static void site(int cmd, u16 a, u16 b, u16 c, u16 d)
{
    site_handler(cmd, a, (i16)b, (i16)c, (i16)d);
}

/* Take cost from drain_timer if that leaves it not negative; whether it
   did. */
static int spend(u16 cost)
{
    u32 left = (u32)drain_timer - cost;

    if ((i32)left < 0)
        return 0;
    drain_timer = (i32)left;
    return 1;
}

/* Animations 3 to 0 off. */
static void anims_off(void)
{
    int i;

    for (i = 3; i >= 0; i--)
        site(SC_ANIM, i, 0xc000, 0, 0);
}

static void script_nop(unsigned char *blk)
{
    (void)blk;
}

/* R1 00DB */
static void r1_00db(unsigned char *blk)
{
    drain_timer = (i32)((u32)drain_timer + (u16)give_amount);
}

/* R2 0040 */
static void r2_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R3 00CE */
static void r3_00ce(unsigned char *blk)
{
    drain_timer = (i32)((u32)drain_timer - 250);
}

/* R3 016F */
static void r3_enter(unsigned char *blk)
{
    u8 day;

    ST8(0xce) = drain_timer >= 250;     /* say_tbl[0], low byte only */
    day = clock_day + 1;
    ST16(0x41)++;
    if ((u8)ST16(0x41) == 4)
        ST8(0xac) = day;                /* flag_4C5A */
    else if ((u8)ST16(0x41) == 1)
        ST8(0xab) = day;                /* flag_4C59 */
}

/* R3 01AF */
static void r3_leave(unsigned char *blk)
{
    ST16(0x3d) = 1;
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R4 00B6 */
static void r4_00b6(unsigned char *blk)
{
    site(SC_BUY_UPGRADES, say_tbl[1], 0, 0, 0);
    say_tbl[0] = site_result;
}

/* R4 00DF */
static void r4_00df(unsigned char *blk)
{
    site(SC_SELL_UPGRADES, 0, 0, 0, 0);
}

/* R4 00EC */
static void r4_00ec(unsigned char *blk)
{
    player_dead = 0;
    drain_timer = 0;
    health = 20;
}

/* R4 0112, R6 016F, R7 00FC, R9 0113, R10 0055, R11 01E1, R23 0282, R27 029C, R28 0066, R29 00D0, R32 0231, R36 00FB, R40 0185, R44 032F, R52 0171 */
static void r4_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R7 0060 */
static void r7_0060(unsigned char *blk)
{
    u16 n;

    site(SC_COUNT_ITEMS, 0, 0, 0, 0);
    /* the count, with both held items added to its low byte */
    n = (site_result & 0xff00) | (u8)(site_result + trade_held[0] + trade_held[1]);
    if ((i16)n > 0x20) {
        site_result = 1;
        return;
    }
    if (trade_held[0] != 0)
        site(SC_ADD_ITEM, 0x5e, trade_held[0], 0, 0);
    if (trade_held[1] != 0)
        site(SC_ADD_ITEM, 0x67, trade_held[1], 0, 0);
    trade_held[0] = trade_held[1] = 0;
}

/* R7 00E2 */
static void r7_00e2(unsigned char *blk)
{
    site(SC_WAIT, 0, 0, 0, 0);
}

/* R8 00F5 */
static void r8_00f5(unsigned char *blk)
{
    ST16(0x43) = (u16)(clock_day + 1);
}

/* R8 01A8 */
static void r8_01a8(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x208), 0x26, 0, 0);
    say_tbl[1] = blk[0x1e1 + (u8)site_result];
}

/* R8 0372 */
static void r8_0372(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x39e), 0, 0);
    say_tbl[0] = site_result;
}

/* R8 0377 */
static void r8_0377(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x3a5), 0, 0);
    say_tbl[0] = site_result;
}

/* R8 037C */
static void r8_037c(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x3ac), 0, 0);
    say_tbl[0] = site_result;
}

/* R8 03B4 */
static void r8_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R9 00C9 */
static void r9_00c9(unsigned char *blk)
{
    ST16(0x79) = (u8)(clock_day + 1);
}

/* R9 00DB */
static void r9_00db(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x101), 0, 0);
    say_tbl[0] = site_result;
}

/* R11 010A */
static void r11_010a(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x145), 0xd, 0, 0);
    say_tbl[1] = blk[0x137 + (u8)site_result];
}

/* R11 01A7 */
static void r11_01a7(unsigned char *blk)
{
    say_tbl[0] = spend(500);
}

/* R12 0141 */
static void r12_0141(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x18c), 0x11, 0, 0);
    say_tbl[1] = blk[0x17a + (u8)site_result];
}

/* R12 0211 */
static void r12_0211(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x237), 0, 0);
    say_tbl[0] = site_result;
}

/* R12 023E */
static void r12_023e(unsigned char *blk)
{
    say_tbl[2] = spend(BLK16(0x280 + 2 * (u8)(give_flag - 0x11)));
}

/* R12 030F */
static void r12_enter(unsigned char *blk)
{
    if ((u8)rec_flag != 0) {
        DS8(ST16(0xe4) + 0x44) = 0xff;
        site(SC_ANIM, 0, 0x4001, 0, 0);
        site(SC_ANIM, 2, 0xc000, 0, 0);
        return;
    }
    DS8(ST16(0xe4) + 0x44) = 0x16;
    site(SC_ANIM, 0, 0xc000, 0, 0);
    site(SC_ANIM, 1, 0xc000, 0, 0);
    site(SC_ANIM, 2, 0x8000, 0, 0);
}

/* R12 0322 */
static void r12_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R17 0033 */
static void r17_enter(unsigned char *blk)
{
    site(SC_SAY, (u8)(ST8(0x87) | 2), 1, 0, 0);
}

/* R19 00B2 */
static void r19_00b2(unsigned char *blk)
{
    say_tbl[0] = spend(500);
}

/* R19 00E1, R29 0096 */
static void r19_00e1(unsigned char *blk)
{
    say_tbl[0] = spend(1000);
}

/* R19 011A */
static void r19_enter(unsigned char *blk)
{
    site(SC_ANIM, 2, 0x400e, 0, 0);
}

/* R19 0131 */
static void r19_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R20 00A8 */
static void r20_00a8(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0xef), 0xd, 0, 0);
    say_tbl[1] = blk[0xe1 + (u8)site_result];
}

/* R20 0151 */
static void r20_enter(unsigned char *blk)
{
    u16 t0;

    if ((i16)((u16)(clock_minutes + 0x1e)) < 0x3c) {
        t0 = (u16)(clock_minutes + 0x1e);
    } else {
        t0 = (u16)((u16)(clock_minutes + 0x1e) - 0x3c);
    }
    say_tbl[0] = t0;
}

/* R20 016B */
static void r20_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R22 0052 */
static void r22_0052(unsigned char *blk)
{
    health_drain = 1;
}

/* R22 0061 */
static void r22_leave(unsigned char *blk)
{
    health_drain = 0;
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R23 00B5 */
static void r23_00b5(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x108), 0x23, 0, 0);
    say_tbl[0] = blk[0xe4 + (u8)site_result];
}

/* R23 0232 */
static void r23_0232(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x262), 0, 0);
    say_tbl[1] = site_result;
}

/* R23 0237 */
static void r23_0237(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x269), 0, 0);
    say_tbl[1] = site_result;
}

/* R23 023C */
static void r23_023c(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x270), 0, 0);
    say_tbl[1] = site_result;
}

/* R24 00B3 */
static void r24_00b3(unsigned char *blk)
{
    site(SC_ANIM, 1, 0x4001, 0, 0);
    site(SC_ANIM, 2, 0, 0, 0);
}

/* R24 00E2 */
static void r24_00e2(unsigned char *blk)
{
    /* a price list in the block, indexed by the word at trade_held+2 */
    say_tbl[0] = spend(DS16(BLK_OFF(0x121) + (u16)(ST16(0xa3) << 1)));
}

/* R24 0137 */
static void r24_enter(unsigned char *blk)
{
    say_tbl[1] = (ST16(0xa3) & 0xff00) | (u8)(ST16(0xa3) + 10);
    site(SC_ANIM, 1, 0xc000, 0, 0);
    site(SC_ANIM, 2, 0xc000, 0, 0);
}

/* R24 0173, R34 013B, R56 00F5 */
static void r24_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R25 00A3 */
static void r25_00a3(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0xca), 0, 0);
    say_tbl[0] = site_result;
}

/* R25 00D1 */
static void r25_00d1(unsigned char *blk)
{
    site(SC_HAS_ITEM, 0x5f, 0, 0, 0);
    say_tbl[1] = site_result;
    site(SC_REMOVE_ITEM, 0x5f, 0xffff, 0, 0);
}

/* R25 0107 */
static void r25_leave(unsigned char *blk)
{
    DS8(ST16(0xe4) + 0x51) = 0xff;
    site(SC_SAY, 0xc, 1, 0, 0);
}

/* R26 00BC */
static void r26_00bc(unsigned char *blk)
{
    site(SC_ROOM_PIC, 0x19, 0, 0, 0);
    anims_off();
    /* Changed from the original, for an obvious bug: it means to set
       say_tbl[0] = -1 through SI, but has already popped the caller's SI,
       so on DOS (SI = room_enter's op, the op 22 at 00B4) it writes -1 to
       DS:04F0, inside res_neuro1, and say_tbl[0] is left alone. */
    say_tbl[0] = -1;
}

/* R26 00F7 */
static void r26_00f7(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x13a), 0x13, 0, 0);
    say_tbl[2] = blk[0x126 + (u8)site_result];
}

/* R26 01D7 */
static void r26_01d7(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x217), 0x10, 0, 0);
    say_tbl[1] = blk[0x206 + (u8)site_result];
}

/* R26 02B6 */
static void r26_enter(unsigned char *blk)
{
    say_tbl[0] = -1;
    if (clock_flag == 0 && (u8)clock_counter == 0) {
        say_tbl[0] = 0;
        clock_counter = 1;
        site(SC_ANIM, 0, 0x4001, 0, 0);
    } else
        anims_off();
}

/* R26 0319 */
static void r26_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R27 00A8 */
static void r27_00a8(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0xfb), 0x23, 0, 0);
    say_tbl[0] = blk[0xd7 + (u8)site_result];
}

/* R27 023D */
static void r27_023d(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x259), 0, 0);
}

/* R27 0242 */
static void r27_0242(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x260), 0, 0);
}

/* R27 0279 */
static void r27_0279(unsigned char *blk)
{
    site(SC_BUY_LEVELS, BLK_OFF(0x28c), 0, 0, 0);
}

/* R32 00C2 */
static void r32_00c2(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x106), 0x14, 0, 0);
    say_tbl[1] = blk[0xf1 + (u8)site_result];
}

/* R32 01BB */
static void r32_01bb(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x1f3), 0, 0);
    say_tbl[0] = site_result;
}

/* R32 01C3 */
static void r32_01c3(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x212), 0, 0);
    say_tbl[0] = site_result;
}

/* R32 01CB */
static void r32_01cb(unsigned char *blk)
{
    site(SC_SHOP, 1, BLK_OFF(0x21f), 0, 0);
    say_tbl[0] = site_result;
}

/* R34 00B4 */
static void r34_00b4(unsigned char *blk)
{
    DS8(ST16(0xe4) + 0xc8) = 0x22;
    ST8(0xb0) = 0xff;
    site(SC_ROOM_PIC, 0x21, 0, 0, 0);
    site(SC_ANIM, 0, 0xc000, 0, 0);
}

/* R34 00FF */
static void r34_enter(unsigned char *blk)
{
    if (ST8(0xb0) != 0) {
        site(SC_ANIM, 0, 0xc000, 0, 0);
        return;
    }
    site(SC_ANIM, 0, 0x4001, 0, 0);
}

/* R36 00CC */
static void r36_00cc(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0xe3), 0, 0);
}

/* R40 00AB */
static void r40_00ab(unsigned char *blk)
{
    site(SC_HAS_ITEM, 0x5e, 0, 0, 0);
}

/* R40 00BC */
static void r40_00bc(unsigned char *blk)
{
    site(SC_REMOVE_ITEM, 0x5e, 1, 0, 0);
}

/* R40 00D1 */
static void r40_00d1(unsigned char *blk)
{
    site(SC_ADD_ITEM, 0xa, 1, 2, 0);
}

/* R40 00ED */
static void r40_00ed(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x118), 0, 0);
    say_tbl[0] = site_result;
}

/* R41 0081 */
static void r41_0081(unsigned char *blk)
{
    DS8(ST16(0xe4) + 0xf3) = 0x2e;
    site(SC_ANIM, 0, 0x8000, 0, 0);
}

/* R41 00B2 */
static void r41_enter(unsigned char *blk)
{
    site(SC_ANIM, 0, 0xc000, 0, 0);
}

/* R41 00C9 */
static void r41_leave(unsigned char *blk)
{
    ST8(0x53) = 0;
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R42 0033 */
static void r42_enter(unsigned char *blk)
{
    ST8(0x53) = 1;
}

/* R44 0128 */
static void r44_0128(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0x16a), 0x12, 0, 0);
    say_tbl[1] = blk[0x157 + (u8)site_result];
}

/* R44 021D */
static void r44_021d(unsigned char *blk)
{
    blk[0x256] = 7;
    blk[0x2bd] = 7;
}

/* R44 022B */
static void r44_022b(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x256), 0, 0);
    say_tbl[0] = site_result;
}

/* R44 0230 */
static void r44_0230(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x2bd), 0, 0);
    say_tbl[0] = site_result;
}

/* R45 0050 */
static void r45_enter(unsigned char *blk)
{
    blk[0x34] = (u8)(blk[0x34] + 1);
}

/* R45 005E */
static void r45_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R46 008A */
static void r46_008a(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0xd5), 0x1d, 0, 0);
    say_tbl[1] = blk[0xb7 + (u8)site_result];
}

/* R46 01DB */
static void r46_01db(unsigned char *blk)
{
    site(SC_SHOP, 0xffff, BLK_OFF(0x201), 0, 0);
    say_tbl[0] = site_result;
}

/* R46 0214 */
static void r46_0214(unsigned char *blk)
{
    site(SC_BUY_LEVELS, BLK_OFF(0x227), 0, 0, 0);
}

/* R46 023E */
static void r46_leave(unsigned char *blk)
{
    if ((u16)ST16(0xa5) != 0) {
        return;
    }
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R50 0065 */
static void r50_0065(unsigned char *blk)
{
    health_drain = 1;
    site(SC_ROOM_PIC, 0x31, 0, 0, 0);
    anims_off();
}

/* R50 00AB */
static void r50_enter(unsigned char *blk)
{
    site(SC_ANIM, 0, 0x4001, 0, 0);
    if (health_drain != 0)
        anims_off();
}

/* R50 00D3 */
static void r50_leave(unsigned char *blk)
{
    health_drain = 0;
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R50 00EC */
static void r50_tick(unsigned char *blk)
{
    if (cur_soft >= 9 && cur_soft <= 15 && ST8(0x40 + cur_soft) == 0) {
        ST8(0x40 + cur_soft)++;         /* soft_uses[cur_soft] */
        cyber_direct++;
    }
    cur_soft = -1;
    if ((u8)health_drain != 0)
        say_tbl[0] = -1;
}

/* R52 00B0 */
static void r52_00b0(unsigned char *blk)
{
    site(SC_FIND_WORD, BLK_OFF(0xd6), 5, 0, 0);
    say_tbl[0] = site_result;
}

/* R52 00FD */
static void r52_00fd(unsigned char *blk)
{
    u16 t0;

    t0 = ST16(0xe4);
    DS16(ST16(0xe4) + 0x147) = 0x3739;
    DS16(t0 + 0x140) = 0x3834;
    DS8(t0 + 0x143) = 0x32;
    site(SC_ANIM, 0, 0x8000, 0, 0);
}

/* R52 011D */
static void r52_011d(unsigned char *blk)
{
    u16 t0;

    t0 = ST16(0xe4);
    DS8(ST16(0xe4) + 0x135) = 0xff;
    DS16(t0 + 0x147) = -1;
    DS16(t0 + 0x140) = 0xff34;
    DS8(t0 + 0x143) = 0xff;
}

/* R52 013F */
static void r52_013f(unsigned char *blk)
{
    DS8(ST16(0xe4) + 0x135) = 0x36;
    site(SC_ANIM, 0, 0x8000, 0, 0);
}

/* R53 00AD */
static void r53_00ad(unsigned char *blk)
{
    site(SC_ROOM_PIC, 0x34, 0, 0, 0);
    site(SC_ANIM, 0, 0xc000, 0, 0);
}

/* R53 00D6 */
static void r53_00d6(unsigned char *blk)
{
    site(SC_ANIM, 0, 0x4001, 0, 0);
}

/* R53 00F0 */
static void r53_00f0(unsigned char *blk)
{
    if (upgrade_bits[0] & 0x20) {
        site_result = 0;
        return;
    }
    drain_timer = (i32)((u32)drain_timer + 3000);
    upgrade_total -= 150;
    upgrade_bits[0] ^= 0x20;
    site_result = 1;
}

/* R53 0142 */
static void r53_enter(unsigned char *blk)
{
    u16 t0;

    if ((i16)((u16)(clock_minutes + 0x1e)) < 0x3c) {
        t0 = (u16)(clock_minutes + 0x1e);
    } else {
        t0 = (u16)((u16)(clock_minutes + 0x1e) - 0x3c);
    }
    say_tbl[0] = t0;
    site(SC_ANIM, 0, 0x4001, 0, 0);
}

/* R53 0175 */
static void r53_leave(unsigned char *blk)
{
    site(SC_CLEAR_SLOTS, 0, 0, 0, 0);
}

/* R56 0077 */
static void r56_0077(unsigned char *blk)
{
    u16 t0;

    site(SC_FIND_WORD, BLK_OFF(0xbd), 3, 0, 0);
    t0 = blk[0xb9 + (u8)site_result];
    say_tbl[2] = blk[0xb9 + (u8)site_result];
    text_num = t0;
    have_text = 1;
}

/* R56 00D5 */
static void r56_enter(unsigned char *blk)
{
    u16 t0;

    give_id = -1;
    if ((i16)((u16)(clock_minutes + 0x1e)) < 0x3c) {
        t0 = (u16)(clock_minutes + 0x1e);
    } else {
        t0 = (u16)((u16)(clock_minutes + 0x1e) - 0x3c);
    }
    say_tbl[0] = t0;
}

/* R57 002A */
static void r57_enter(unsigned char *blk)
{
    say_tbl[0] = 0;
}

/* R57 0039 */
static void r57_tick(unsigned char *blk)
{
    u8 n;

    if (say_tbl[0] != 0)
        return;
    say_tbl[0]++;
    if (rec_state < 0 || (i16)clock_day < rec_state)
        return;
    rec_state = clock_day + 7;
    n = 3;
    if (ST8(0xc5) != 2) {               /* health_drain+8 */
        ST8(0xc5)++;
        drain_timer = (i32)((u32)drain_timer + 10000);
        n = 2;
    }
    site(SC_SAY2, n, 1, 0, 0);
}

/* DB1 009D */
static void db1_009d(unsigned char *blk)
{
    say_tbl[0] = spend(200) ? 0x19 : 0x1a;
    site(SC_LINE, say_tbl[0], 0, 0, 0);
    site(SC_WAIT, 0, 0, 0, 0);
}

/* DB2 00B8 */
static void db2_00b8(unsigned char *blk)
{
    site(SC_PRICES, 0xc, 0xcf, 0, 0);
}

/* DB2 0127 */
static void db2_0127(unsigned char *blk)
{
    site(SC_PRICES, 0xe, 0x13f, 0, 0);
}

/* DB3 00EB */
static void db3_00eb(unsigned char *blk)
{
    site(SC_RANK, 0, 0, 0, 0);
}

/* DB3 0110 */
static void db3_0110(unsigned char *blk)
{
    site(SC_RANK, 1, 1, 0x131, 0);
}

/* DB3 0115 */
static void db3_0115(unsigned char *blk)
{
    site(SC_RANK, 1, 0, 0x131, 0);
}

/* DB4 0097 */
static void db4_0097(unsigned char *blk)
{
    site(SC_TRADE, 0, 0, 0, 0);
}

/* DB4 017D */
static void db4_017d(unsigned char *blk)
{
    site(SC_SETTLE, 2, 0, 0, 0);
}

/* DB4 0182 */
static void db4_0182(unsigned char *blk)
{
    site(SC_SETTLE, 3, 0, 0, 0);
}

/* DB5 00D0 */
static void db5_00d0(unsigned char *blk)
{
    if (search_rank >= 0) {
        site(SC_RES_TEXT, (u8)search_rank, 0, 0, 0);
        return;
    }
}

/* DB5 0100 */
static void db5_0100(unsigned char *blk)
{
    site(SC_RES_TEXT, 0, 2, 0, 0);
}

/* DB5 0103 */
static void db5_0103(unsigned char *blk)
{
    site(SC_RES_TEXT, 0, 3, 0, 0);
}

/* DB5 0106 */
static void db5_0106(unsigned char *blk)
{
    site(SC_RES_TEXT, 0, 1, 0, 0);
}

/* DB5 0208 */
static void db5_0208(unsigned char *blk)
{
    site(SC_SEARCH, BLK_OFF(0x13e), BLK_OFF(0x13e), 1, 0);
}

/* DB6 00E5 */
static void db6_00e5(unsigned char *blk)
{
    site(SC_SEARCH, BLK_OFF(0x8f), BLK_OFF(0xa7), 0, 0);
}

/* DB12 027C */
static void db12_027c(unsigned char *blk)
{
    site(SC_LEVEL_UP, 1, 1, 0, 0);
}

/* DB12 028B */
static void db12_028b(unsigned char *blk)
{
    site(SC_LEVEL_UP, 1, 3, 0, 0);
}

/* DB17 01C2 */
static void db17_01c2(unsigned char *blk)
{
    site(SC_BONUS, 0, 0, 0, 0);
}

/* DB18 0235, DB30 0232 */
static void db18_0235(unsigned char *blk)
{
    /* Waits (int 1Ah) until the BIOS tick count's low word is 60 more
       than at the start: about three seconds. */
    delay(60);
}

/* DB18 0249 */
static void db18_0249(unsigned char *blk)
{
    site_result = 0;
    site(SC_PASSWORD, 0x10, 0, 5, 0x2d1);
}

/* DB18 0252 */
static void db18_0252(unsigned char *blk)
{
    site_result = 0;
    site(SC_PASSWORD, 0x10, 0, 8, 0x2eb);
}

/* DB18 025B */
static void db18_025b(unsigned char *blk)
{
    site_result = 0;
    site(SC_PASSWORD, 0x10, 0, 0xc, 0x2f4);
}

/* DB18 0294 */
static void db18_0294(unsigned char *blk)
{
    site(SC_SHOW_AMOUNT, 0, 0, 0, 0);
}

/* DB18 02A7 */
static void db18_02a7(unsigned char *blk)
{
    site(SC_ASK_AMOUNT, 0, 0, 0, 0);
}

/* DB18 02BA */
static void db18_02ba(unsigned char *blk)
{
    site(SC_PAY_AMOUNT, 0, 0, 0, 0);
}

/* DB21 00A7 */
static void db21_00a7(unsigned char *blk)
{
    site(SC_BANK_OPEN, 0, 0, 0, 0);
}

/* DB21 00FC */
static void db21_00fc(unsigned char *blk)
{
    site(SC_BANK_SHOW, 0, 0, 0, 0);
}

/* DB21 0120 */
static void db21_0120(unsigned char *blk)
{
    site(SC_WITHDRAW, 0, 0, 0, 0);
}

/* DB21 0144 */
static void db21_0144(unsigned char *blk)
{
    site(SC_DEPOSIT, 0, 0, 0, 0);
}

/* DB25 005C */
static void db25_005c(unsigned char *blk)
{
    site(SC_LOOKUP, 0x73, 0x119, 0, 0);
}

/* DB25 01E4 */
static void db25_01e4(unsigned char *blk)
{
    site(SC_LEVEL_UP, 7, 3, 0, 0);
}

/* DB30 0246 */
static void db30_0246(unsigned char *blk)
{
    site_result = 0;
    site(SC_PASSWORD, 0x10, 0, 5, 0x2d7);
}

/* DB30 024F */
static void db30_024f(unsigned char *blk)
{
    site_result = 0;
    site(SC_PASSWORD, 0x10, 0, 7, 0x2e4);
}

/* DB30 0258 */
static void db30_0258(unsigned char *blk)
{
    site_result = 0;
    site(SC_PASSWORD, 0x10, 0, 0xa, 0x2f1);
}

/* DB30 0261 */
static void db30_0261(unsigned char *blk)
{
    site_result = 0;
    site(SC_PASSWORD, 0x10, 0, 0xc, 0x2fa);
}

/* DB30 029A */
static void db30_029a(unsigned char *blk)
{
    site(SC_SHOW_AMOUNT, 1, 0, 0, 0);
}

/* DB30 02AD */
static void db30_02ad(unsigned char *blk)
{
    site(SC_ASK_AMOUNT, 1, 0, 0, 0);
}

/* DB30 02C0 */
static void db30_02c0(unsigned char *blk)
{
    site(SC_PAY_AMOUNT, 1, 0, 0, 0);
}

/* DB32 00E7 */
static void db32_00e7(unsigned char *blk)
{
    site(SC_LEVEL_UP, 0xb, 4, 0, 0);
}

/* DB32 00F4 */
static void db32_00f4(unsigned char *blk)
{
    site(SC_LEVEL_UP, 0xc, 4, 0, 0);
}

/* DB32 0101 */
static void db32_0101(unsigned char *blk)
{
    site(SC_LEVEL_UP, 0xd, 4, 0, 0);
}

/* DB32 010E */
static void db32_010e(unsigned char *blk)
{
    site(SC_LEVEL_UP, 0xa, 3, 0, 0);
}

/* DB32 011B */
static void db32_011b(unsigned char *blk)
{
    site(SC_LEVEL_UP, 9, 4, 0, 0);
}

/* DB34 004E */
static void db34_004e(unsigned char *blk)
{
    if (ST8(0x87) == 0) {
        DS8(ST16(0xe4) + 0x65) = 8;
    }
}

/* BEGIN GENERATED by tools/scripts/script_table.py: do not edit */
static const u16 sp0[] = { 0xdb, 32, 0 };
static const u16 sp1[] = { 0xfb, 1, 0 };
static const u16 sp2[] = { 0xfc, 1, 0 };
static const u16 sp3[] = { 0xfd, 1, 0 };
static const u16 sp4[] = { 0x3f, 1, 0 };
static const u16 sp5[] = { 0x40, 11, 0x4c, 10, 0 };
static const u16 sp6[] = { 0x4b, 1, 0 };
static const u16 sp7[] = { 0xce, 21, 0x1c8, 10, 0 };
static const u16 sp8[] = { 0x16f, 64, 0x1c8, 10, 0 };
static const u16 sp9[] = { 0x1af, 24, 0x1c8, 10, 0 };
static const u16 sp10[] = { 0x1c7, 1, 0 };
static const u16 sp11[] = { 0xb6, 41, 0x107, 10, 0 };
static const u16 sp12[] = { 0xdf, 13, 0x107, 10, 0 };
static const u16 sp13[] = { 0xec, 37, 0 };
static const u16 sp14[] = { 0x111, 1, 0 };
static const u16 sp15[] = { 0x107, 10, 0x112, 11, 0 };
static const u16 sp16[] = { 0x11d, 1, 0 };
static const u16 sp17[] = { 0x29, 1, 0 };
static const u16 sp18[] = { 0x2a, 1, 0 };
static const u16 sp19[] = { 0x2b, 1, 0 };
static const u16 sp20[] = { 0x16e, 1, 0 };
static const u16 sp21[] = { 0x164, 10, 0x16f, 11, 0 };
static const u16 sp22[] = { 0x17a, 1, 0 };
static const u16 sp23[] = { 0x60, 130, 0xf1, 10, 0 };
static const u16 sp24[] = { 0xe2, 25, 0 };
static const u16 sp25[] = { 0xf1, 10, 0xfc, 11, 0 };
static const u16 sp26[] = { 0x107, 1, 0 };
static const u16 sp27[] = { 0xf5, 17, 0x1d7, 10, 0 };
static const u16 sp28[] = { 0x1a8, 57, 0 };
static const u16 sp29[] = { 0x1d7, 10, 0x372, 5, 0x37f, 31, 0 };
static const u16 sp30[] = { 0x1d7, 10, 0x377, 5, 0x37f, 31, 0 };
static const u16 sp31[] = { 0x1d7, 10, 0x37c, 34, 0 };
static const u16 sp32[] = { 0x3b3, 1, 0 };
static const u16 sp33[] = { 0x1d7, 10, 0x3b4, 11, 0 };
static const u16 sp34[] = { 0x3bf, 1, 0 };
static const u16 sp35[] = { 0xc9, 18, 0x108, 10, 0 };
static const u16 sp36[] = { 0xdb, 38, 0x108, 10, 0 };
static const u16 sp37[] = { 0x112, 1, 0 };
static const u16 sp38[] = { 0x108, 10, 0x113, 11, 0 };
static const u16 sp39[] = { 0x11e, 1, 0 };
static const u16 sp40[] = { 0x54, 1, 0 };
static const u16 sp41[] = { 0x4a, 10, 0x55, 11, 0 };
static const u16 sp42[] = { 0x60, 1, 0 };
static const u16 sp43[] = { 0x10a, 45, 0x1d6, 10, 0 };
static const u16 sp44[] = { 0x1a7, 57, 0 };
static const u16 sp45[] = { 0x1e0, 1, 0 };
static const u16 sp46[] = { 0x1d6, 10, 0x1e1, 11, 0 };
static const u16 sp47[] = { 0x1ec, 1, 0 };
static const u16 sp48[] = { 0x141, 57, 0 };
static const u16 sp49[] = { 0x170, 10, 0x211, 38, 0 };
static const u16 sp50[] = { 0x170, 10, 0x23e, 66, 0 };
static const u16 sp51[] = { 0x170, 10, 0x286, 156, 0 };
static const u16 sp52[] = { 0x170, 10, 0x322, 11, 0 };
static const u16 sp53[] = { 0x32d, 1, 0 };
static const u16 sp54[] = { 0x29, 46, 0 };
static const u16 sp55[] = { 0x57, 1, 0 };
static const u16 sp56[] = { 0x58, 1, 0 };
static const u16 sp57[] = { 0xb2, 47, 0x110, 10, 0 };
static const u16 sp58[] = { 0xe1, 57, 0 };
static const u16 sp59[] = { 0x110, 33, 0 };
static const u16 sp60[] = { 0x110, 10, 0x131, 11, 0 };
static const u16 sp61[] = { 0x13c, 1, 0 };
static const u16 sp62[] = { 0xa8, 57, 0 };
static const u16 sp63[] = { 0xd7, 10, 0x151, 26, 0 };
static const u16 sp64[] = { 0xd7, 10, 0x16b, 11, 0 };
static const u16 sp65[] = { 0x176, 1, 0 };
static const u16 sp66[] = { 0x51, 1, 0 };
static const u16 sp67[] = { 0x47, 10, 0x52, 15, 0 };
static const u16 sp68[] = { 0x47, 10, 0x61, 24, 0 };
static const u16 sp69[] = { 0x79, 1, 0 };
static const u16 sp70[] = { 0xb5, 47, 0x277, 10, 0 };
static const u16 sp71[] = { 0x232, 5, 0x23f, 35, 0x277, 10, 0 };
static const u16 sp72[] = { 0x237, 5, 0x23f, 35, 0x277, 10, 0 };
static const u16 sp73[] = { 0x23c, 38, 0x277, 10, 0 };
static const u16 sp74[] = { 0x281, 1, 0 };
static const u16 sp75[] = { 0x277, 10, 0x282, 11, 0 };
static const u16 sp76[] = { 0x28d, 1, 0 };
static const u16 sp77[] = { 0xb3, 46, 0x12d, 10, 0 };
static const u16 sp78[] = { 0xe1, 1, 0 };
static const u16 sp79[] = { 0xe2, 63, 0x12d, 10, 0 };
static const u16 sp80[] = { 0x12d, 70, 0 };
static const u16 sp81[] = { 0x12d, 10, 0x173, 11, 0 };
static const u16 sp82[] = { 0x17e, 1, 0 };
static const u16 sp83[] = { 0x99, 49, 0 };
static const u16 sp84[] = { 0x99, 10, 0xd1, 52, 0 };
static const u16 sp85[] = { 0x105, 1, 0 };
static const u16 sp86[] = { 0x106, 1, 0 };
static const u16 sp87[] = { 0x99, 10, 0x107, 36, 0 };
static const u16 sp88[] = { 0xbc, 59, 0x2ac, 10, 0 };
static const u16 sp89[] = { 0xf7, 47, 0x2ac, 10, 0 };
static const u16 sp90[] = { 0x1d7, 47, 0x2ac, 10, 0 };
static const u16 sp91[] = { 0x2ac, 109, 0 };
static const u16 sp92[] = { 0x2ac, 10, 0x319, 11, 0 };
static const u16 sp93[] = { 0x324, 1, 0 };
static const u16 sp94[] = { 0xa8, 47, 0x291, 10, 0 };
static const u16 sp95[] = { 0x23d, 5, 0x245, 20, 0x291, 10, 0 };
static const u16 sp96[] = { 0x242, 23, 0x291, 10, 0 };
static const u16 sp97[] = { 0x279, 19, 0x291, 10, 0 };
static const u16 sp98[] = { 0x29b, 1, 0 };
static const u16 sp99[] = { 0x291, 10, 0x29c, 11, 0 };
static const u16 sp100[] = { 0x2a7, 1, 0 };
static const u16 sp101[] = { 0x65, 1, 0 };
static const u16 sp102[] = { 0x5b, 10, 0x66, 11, 0 };
static const u16 sp103[] = { 0x71, 1, 0 };
static const u16 sp104[] = { 0x96, 57, 0 };
static const u16 sp105[] = { 0xcf, 1, 0 };
static const u16 sp106[] = { 0xc5, 10, 0xd0, 11, 0 };
static const u16 sp107[] = { 0xdb, 1, 0 };
static const u16 sp108[] = { 0xc2, 47, 0x226, 10, 0 };
static const u16 sp109[] = { 0x1bb, 8, 0x1d1, 34, 0x226, 10, 0 };
static const u16 sp110[] = { 0x1c3, 8, 0x1d1, 34, 0x226, 10, 0 };
static const u16 sp111[] = { 0x1cb, 40, 0x226, 10, 0 };
static const u16 sp112[] = { 0x230, 1, 0 };
static const u16 sp113[] = { 0x226, 10, 0x231, 11, 0 };
static const u16 sp114[] = { 0x23c, 1, 0 };
static const u16 sp115[] = { 0xb4, 75, 0 };
static const u16 sp116[] = { 0xf5, 70, 0 };
static const u16 sp117[] = { 0xf5, 10, 0x13b, 11, 0 };
static const u16 sp118[] = { 0x146, 1, 0 };
static const u16 sp119[] = { 0x2c, 1, 0 };
static const u16 sp120[] = { 0xcc, 23, 0xf0, 10, 0 };
static const u16 sp121[] = { 0xfa, 1, 0 };
static const u16 sp122[] = { 0xf0, 10, 0xfb, 11, 0 };
static const u16 sp123[] = { 0xab, 17, 0x17a, 10, 0 };
static const u16 sp124[] = { 0xbc, 21, 0x17a, 10, 0 };
static const u16 sp125[] = { 0xd1, 28, 0x17a, 10, 0 };
static const u16 sp126[] = { 0xed, 5, 0xf5, 35, 0x17a, 10, 0 };
static const u16 sp127[] = { 0x184, 1, 0 };
static const u16 sp128[] = { 0x17a, 10, 0x185, 11, 0 };
static const u16 sp129[] = { 0x190, 1, 0 };
static const u16 sp130[] = { 0x81, 49, 0 };
static const u16 sp131[] = { 0xa8, 33, 0 };
static const u16 sp132[] = { 0xa8, 10, 0xc9, 23, 0 };
static const u16 sp133[] = { 0xe0, 1, 0 };
static const u16 sp134[] = { 0x29, 23, 0 };
static const u16 sp135[] = { 0x40, 1, 0 };
static const u16 sp136[] = { 0x41, 1, 0 };
static const u16 sp137[] = { 0x128, 47, 0x324, 10, 0 };
static const u16 sp138[] = { 0x21d, 14, 0x324, 10, 0 };
static const u16 sp139[] = { 0x22b, 5, 0x233, 35, 0x324, 10, 0 };
static const u16 sp140[] = { 0x230, 38, 0x324, 10, 0 };
static const u16 sp141[] = { 0x32e, 1, 0 };
static const u16 sp142[] = { 0x324, 10, 0x32f, 11, 0 };
static const u16 sp143[] = { 0x33a, 1, 0 };
static const u16 sp144[] = { 0x46, 24, 0 };
static const u16 sp145[] = { 0x46, 10, 0x5e, 11, 0 };
static const u16 sp146[] = { 0x69, 1, 0 };
static const u16 sp147[] = { 0x8a, 45, 0x1d1, 10, 0 };
static const u16 sp148[] = { 0x1d1, 48, 0 };
static const u16 sp149[] = { 0x1d1, 10, 0x214, 19, 0 };
static const u16 sp150[] = { 0x23d, 1, 0 };
static const u16 sp151[] = { 0x1d1, 10, 0x23e, 26, 0 };
static const u16 sp152[] = { 0x258, 1, 0 };
static const u16 sp153[] = { 0x65, 70, 0 };
static const u16 sp154[] = { 0x85, 78, 0 };
static const u16 sp155[] = { 0xa1, 10, 0xd3, 25, 0 };
static const u16 sp156[] = { 0xa1, 10, 0xec, 62, 0 };
static const u16 sp157[] = { 0xb0, 38, 0x166, 10, 0 };
static const u16 sp158[] = { 0xfd, 30, 0x14f, 33, 0 };
static const u16 sp159[] = { 0x11d, 34, 0x166, 10, 0 };
static const u16 sp160[] = { 0x13f, 49, 0 };
static const u16 sp161[] = { 0x170, 1, 0 };
static const u16 sp162[] = { 0x166, 10, 0x171, 11, 0 };
static const u16 sp163[] = { 0x17c, 1, 0 };
static const u16 sp164[] = { 0xad, 41, 0x138, 10, 0 };
static const u16 sp165[] = { 0xd6, 26, 0x138, 10, 0 };
static const u16 sp166[] = { 0xf0, 82, 0 };
static const u16 sp167[] = { 0x138, 61, 0 };
static const u16 sp168[] = { 0x138, 10, 0x175, 11, 0 };
static const u16 sp169[] = { 0x180, 1, 0 };
static const u16 sp170[] = { 0x77, 66, 0 };
static const u16 sp171[] = { 0xaf, 10, 0xd5, 32, 0 };
static const u16 sp172[] = { 0xaf, 10, 0xf5, 11, 0 };
static const u16 sp173[] = { 0x100, 1, 0 };
static const u16 sp174[] = { 0x2a, 14, 0x9d, 10, 0 };
static const u16 sp175[] = { 0x38, 1, 0 };
static const u16 sp176[] = { 0x39, 110, 0 };
static const u16 sp177[] = { 0x9d, 87, 0 };
static const u16 sp178[] = { 0xae, 33, 0 };
static const u16 sp179[] = { 0xae, 10, 0x127, 23, 0 };
static const u16 sp180[] = { 0xe1, 29, 0 };
static const u16 sp181[] = { 0xe1, 10, 0x110, 4, 0x117, 26, 0 };
static const u16 sp182[] = { 0xe1, 10, 0x115, 28, 0 };
static const u16 sp183[] = { 0x97, 15, 0x196, 10, 0 };
static const u16 sp184[] = { 0x17d, 5, 0x185, 16, 0x196, 10, 0 };
static const u16 sp185[] = { 0x182, 19, 0x196, 10, 0 };
static const u16 sp186[] = { 0xd0, 20, 0x10a, 21, 0x22b, 10, 0 };
static const u16 sp187[] = { 0x100, 31, 0x22b, 10, 0 };
static const u16 sp188[] = { 0x103, 28, 0x22b, 10, 0 };
static const u16 sp189[] = { 0x106, 25, 0x22b, 10, 0 };
static const u16 sp190[] = { 0x208, 33, 0x22b, 10, 0 };
static const u16 sp191[] = { 0xe5, 42, 0 };
static const u16 sp192[] = { 0x27c, 8, 0x294, 27, 0 };
static const u16 sp193[] = { 0x28b, 8, 0x294, 27, 0 };
static const u16 sp194[] = { 0x1c2, 23, 0 };
static const u16 sp195[] = { 0x235, 20, 0 };
static const u16 sp196[] = { 0x249, 8, 0x264, 48, 0 };
static const u16 sp197[] = { 0x252, 8, 0x264, 48, 0 };
static const u16 sp198[] = { 0x25b, 8, 0x264, 48, 0 };
static const u16 sp199[] = { 0x28a, 29, 0 };
static const u16 sp200[] = { 0x28a, 10, 0x2a7, 19, 0 };
static const u16 sp201[] = { 0x28a, 10, 0x2ba, 19, 0 };
static const u16 sp202[] = { 0xa7, 25, 0 };
static const u16 sp203[] = { 0xb6, 10, 0xfc, 15, 0 };
static const u16 sp204[] = { 0xb6, 10, 0x120, 15, 0 };
static const u16 sp205[] = { 0xb6, 10, 0x144, 15, 0 };
static const u16 sp206[] = { 0x5c, 23, 0x1eb, 10, 0 };
static const u16 sp207[] = { 0x1e4, 6, 0x1eb, 31, 0 };
static const u16 sp208[] = { 0xa7, 1, 0 };
static const u16 sp209[] = { 0xb7, 1, 0 };
static const u16 sp210[] = { 0xbc, 1, 0 };
static const u16 sp211[] = { 0xbd, 1, 0 };
static const u16 sp212[] = { 0xbe, 1, 0 };
static const u16 sp213[] = { 0xd0, 1, 0 };
static const u16 sp214[] = { 0x232, 20, 0 };
static const u16 sp215[] = { 0x246, 8, 0x26a, 48, 0 };
static const u16 sp216[] = { 0x24f, 8, 0x26a, 48, 0 };
static const u16 sp217[] = { 0x258, 8, 0x26a, 48, 0 };
static const u16 sp218[] = { 0x261, 8, 0x26a, 48, 0 };
static const u16 sp219[] = { 0x290, 29, 0 };
static const u16 sp220[] = { 0x290, 10, 0x2ad, 19, 0 };
static const u16 sp221[] = { 0x290, 10, 0x2c0, 19, 0 };
static const u16 sp222[] = { 0xe7, 6, 0x122, 31, 0 };
static const u16 sp223[] = { 0xf4, 6, 0x122, 31, 0 };
static const u16 sp224[] = { 0x101, 6, 0x122, 31, 0 };
static const u16 sp225[] = { 0x10e, 6, 0x122, 31, 0 };
static const u16 sp226[] = { 0x11b, 6, 0x122, 31, 0 };
static const u16 sp227[] = { 0x4e, 23, 0x66, 10, 0 };
static const struct native natives[] = {
    { 0x00db, sp0, 0xfca0e838UL, r1_00db },   /* R1.BIH */
    { 0x00fb, sp1, 0x4e0b3d0aUL, script_nop },   /* R1.BIH */
    { 0x00fc, sp2, 0x4e0b3d0aUL, script_nop },   /* R1.BIH */
    { 0x00fd, sp3, 0x4e0b3d0aUL, script_nop },   /* R1.BIH */
    { 0x003f, sp4, 0x4e0b3d0aUL, script_nop },   /* R2.BIH */
    { 0x0040, sp5, 0x78635e55UL, r2_leave },   /* R2.BIH */
    { 0x004b, sp6, 0x4e0b3d0aUL, script_nop },   /* R2.BIH */
    { 0x00ce, sp7, 0x318f943cUL, r3_00ce },   /* R3.BIH */
    { 0x016f, sp8, 0x53c8aa4cUL, r3_enter },   /* R3.BIH */
    { 0x01af, sp9, 0x00bf8772UL, r3_leave },   /* R3.BIH */
    { 0x01c7, sp10, 0x4e0b3d0aUL, script_nop },   /* R3.BIH */
    { 0x00b6, sp11, 0xc2aac747UL, r4_00b6 },   /* R4.BIH */
    { 0x00df, sp12, 0x53f3b48bUL, r4_00df },   /* R4.BIH */
    { 0x00ec, sp13, 0xe5e18a9fUL, r4_00ec },   /* R4.BIH */
    { 0x0111, sp14, 0x4e0b3d0aUL, script_nop },   /* R4.BIH */
    { 0x0112, sp15, 0x6c39d121UL, r4_leave },   /* R4.BIH */
    { 0x011d, sp16, 0x4e0b3d0aUL, script_nop },   /* R4.BIH */
    { 0x0029, sp17, 0x4e0b3d0aUL, script_nop },   /* R5.BIH */
    { 0x002a, sp18, 0x4e0b3d0aUL, script_nop },   /* R5.BIH */
    { 0x002b, sp19, 0x4e0b3d0aUL, script_nop },   /* R5.BIH */
    { 0x016e, sp20, 0x4e0b3d0aUL, script_nop },   /* R6.BIH */
    { 0x016f, sp21, 0x452d4040UL, r4_leave },   /* R6.BIH */
    { 0x017a, sp22, 0x4e0b3d0aUL, script_nop },   /* R6.BIH */
    { 0x0060, sp23, 0xee8bf827UL, r7_0060 },   /* R7.BIH */
    { 0x00e2, sp24, 0x8c29f3b1UL, r7_00e2 },   /* R7.BIH */
    { 0x00fc, sp25, 0xa4155888UL, r4_leave },   /* R7.BIH */
    { 0x0107, sp26, 0x4e0b3d0aUL, script_nop },   /* R7.BIH */
    { 0x00f5, sp27, 0xa315aea4UL, r8_00f5 },   /* R8.BIH */
    { 0x01a8, sp28, 0x5fd96b42UL, r8_01a8 },   /* R8.BIH */
    { 0x0372, sp29, 0xe342229eUL, r8_0372 },   /* R8.BIH */
    { 0x0377, sp30, 0xcb008dfcUL, r8_0377 },   /* R8.BIH */
    { 0x037c, sp31, 0xbf02e20dUL, r8_037c },   /* R8.BIH */
    { 0x03b3, sp32, 0x4e0b3d0aUL, script_nop },   /* R8.BIH */
    { 0x03b4, sp33, 0xef683fe4UL, r8_leave },   /* R8.BIH */
    { 0x03bf, sp34, 0x4e0b3d0aUL, script_nop },   /* R8.BIH */
    { 0x00c9, sp35, 0x115e8836UL, r9_00c9 },   /* R9.BIH */
    { 0x00db, sp36, 0x180c34ddUL, r9_00db },   /* R9.BIH */
    { 0x0112, sp37, 0x4e0b3d0aUL, script_nop },   /* R9.BIH */
    { 0x0113, sp38, 0x44120594UL, r4_leave },   /* R9.BIH */
    { 0x011e, sp39, 0x4e0b3d0aUL, script_nop },   /* R9.BIH */
    { 0x0054, sp40, 0x4e0b3d0aUL, script_nop },   /* R10.BIH */
    { 0x0055, sp41, 0x7b758169UL, r4_leave },   /* R10.BIH */
    { 0x0060, sp42, 0x4e0b3d0aUL, script_nop },   /* R10.BIH */
    { 0x010a, sp43, 0x903e46f2UL, r11_010a },   /* R11.BIH */
    { 0x01a7, sp44, 0xc9c48787UL, r11_01a7 },   /* R11.BIH */
    { 0x01e0, sp45, 0x4e0b3d0aUL, script_nop },   /* R11.BIH */
    { 0x01e1, sp46, 0xd35b439eUL, r4_leave },   /* R11.BIH */
    { 0x01ec, sp47, 0x4e0b3d0aUL, script_nop },   /* R11.BIH */
    { 0x0141, sp48, 0x0d4e9fbcUL, r12_0141 },   /* R12.BIH */
    { 0x0211, sp49, 0xcf5b18daUL, r12_0211 },   /* R12.BIH */
    { 0x023e, sp50, 0x26c8bb52UL, r12_023e },   /* R12.BIH */
    { 0x030f, sp51, 0x65529018UL, r12_enter },   /* R12.BIH */
    { 0x0322, sp52, 0x0b196f7aUL, r12_leave },   /* R12.BIH */
    { 0x032d, sp53, 0x4e0b3d0aUL, script_nop },   /* R12.BIH */
    { 0x0033, sp54, 0xdf3f3b59UL, r17_enter },   /* R17.BIH */
    { 0x0057, sp55, 0x4e0b3d0aUL, script_nop },   /* R17.BIH */
    { 0x0058, sp56, 0x4e0b3d0aUL, script_nop },   /* R17.BIH */
    { 0x00b2, sp57, 0xc3b6eeb2UL, r19_00b2 },   /* R19.BIH */
    { 0x00e1, sp58, 0xeadbb4a7UL, r19_00e1 },   /* R19.BIH */
    { 0x011a, sp59, 0x8b5b4f41UL, r19_enter },   /* R19.BIH */
    { 0x0131, sp60, 0x0c65da36UL, r19_leave },   /* R19.BIH */
    { 0x013c, sp61, 0x4e0b3d0aUL, script_nop },   /* R19.BIH */
    { 0x00a8, sp62, 0x46efc466UL, r20_00a8 },   /* R20.BIH */
    { 0x0151, sp63, 0xc5c5330fUL, r20_enter },   /* R20.BIH */
    { 0x016b, sp64, 0x8e5d065dUL, r20_leave },   /* R20.BIH */
    { 0x0176, sp65, 0x4e0b3d0aUL, script_nop },   /* R20.BIH */
    { 0x0051, sp66, 0x4e0b3d0aUL, script_nop },   /* R22.BIH */
    { 0x0052, sp67, 0xcb021cd2UL, r22_0052 },   /* R22.BIH */
    { 0x0061, sp68, 0xda527614UL, r22_leave },   /* R22.BIH */
    { 0x0079, sp69, 0x4e0b3d0aUL, script_nop },   /* R22.BIH */
    { 0x00b5, sp70, 0x331f80b3UL, r23_00b5 },   /* R23.BIH */
    { 0x0232, sp71, 0x98189bf0UL, r23_0232 },   /* R23.BIH */
    { 0x0237, sp72, 0x955331d6UL, r23_0237 },   /* R23.BIH */
    { 0x023c, sp73, 0x0a20bcbbUL, r23_023c },   /* R23.BIH */
    { 0x0281, sp74, 0x4e0b3d0aUL, script_nop },   /* R23.BIH */
    { 0x0282, sp75, 0x3b44d3d4UL, r4_leave },   /* R23.BIH */
    { 0x028d, sp76, 0x4e0b3d0aUL, script_nop },   /* R23.BIH */
    { 0x00b3, sp77, 0x50ab3d60UL, r24_00b3 },   /* R24.BIH */
    { 0x00e1, sp78, 0x4e0b3d0aUL, script_nop },   /* R24.BIH */
    { 0x00e2, sp79, 0x1cbec910UL, r24_00e2 },   /* R24.BIH */
    { 0x0137, sp80, 0x5547585bUL, r24_enter },   /* R24.BIH */
    { 0x0173, sp81, 0xfc974cbeUL, r24_leave },   /* R24.BIH */
    { 0x017e, sp82, 0x4e0b3d0aUL, script_nop },   /* R24.BIH */
    { 0x00a3, sp83, 0xfa378138UL, r25_00a3 },   /* R25.BIH */
    { 0x00d1, sp84, 0xa098beb7UL, r25_00d1 },   /* R25.BIH */
    { 0x0105, sp85, 0x4e0b3d0aUL, script_nop },   /* R25.BIH */
    { 0x0106, sp86, 0x4e0b3d0aUL, script_nop },   /* R25.BIH */
    { 0x0107, sp87, 0xd15e3119UL, r25_leave },   /* R25.BIH */
    { 0x00bc, sp88, 0x0d9c131eUL, r26_00bc },   /* R26.BIH */
    { 0x00f7, sp89, 0xcdb919d1UL, r26_00f7 },   /* R26.BIH */
    { 0x01d7, sp90, 0x630b67afUL, r26_01d7 },   /* R26.BIH */
    { 0x02b6, sp91, 0x8306a92eUL, r26_enter },   /* R26.BIH */
    { 0x0319, sp92, 0x0dd6c92bUL, r26_leave },   /* R26.BIH */
    { 0x0324, sp93, 0x4e0b3d0aUL, script_nop },   /* R26.BIH */
    { 0x00a8, sp94, 0x7e553998UL, r27_00a8 },   /* R27.BIH */
    { 0x023d, sp95, 0xf1284bcbUL, r27_023d },   /* R27.BIH */
    { 0x0242, sp96, 0xe914c554UL, r27_0242 },   /* R27.BIH */
    { 0x0279, sp97, 0x51b4be4aUL, r27_0279 },   /* R27.BIH */
    { 0x029b, sp98, 0x4e0b3d0aUL, script_nop },   /* R27.BIH */
    { 0x029c, sp99, 0xf0325ebeUL, r4_leave },   /* R27.BIH */
    { 0x02a7, sp100, 0x4e0b3d0aUL, script_nop },   /* R27.BIH */
    { 0x0065, sp101, 0x4e0b3d0aUL, script_nop },   /* R28.BIH */
    { 0x0066, sp102, 0x2d53d33eUL, r4_leave },   /* R28.BIH */
    { 0x0071, sp103, 0x4e0b3d0aUL, script_nop },   /* R28.BIH */
    { 0x0096, sp104, 0x19f59773UL, r19_00e1 },   /* R29.BIH */
    { 0x00cf, sp105, 0x4e0b3d0aUL, script_nop },   /* R29.BIH */
    { 0x00d0, sp106, 0x002322acUL, r4_leave },   /* R29.BIH */
    { 0x00db, sp107, 0x4e0b3d0aUL, script_nop },   /* R29.BIH */
    { 0x00c2, sp108, 0xe143c9b6UL, r32_00c2 },   /* R32.BIH */
    { 0x01bb, sp109, 0xb79ae3aeUL, r32_01bb },   /* R32.BIH */
    { 0x01c3, sp110, 0xc6876d26UL, r32_01c3 },   /* R32.BIH */
    { 0x01cb, sp111, 0xa7e7348fUL, r32_01cb },   /* R32.BIH */
    { 0x0230, sp112, 0x4e0b3d0aUL, script_nop },   /* R32.BIH */
    { 0x0231, sp113, 0xc3f3782fUL, r4_leave },   /* R32.BIH */
    { 0x023c, sp114, 0x4e0b3d0aUL, script_nop },   /* R32.BIH */
    { 0x00b4, sp115, 0xe7c69014UL, r34_00b4 },   /* R34.BIH */
    { 0x00ff, sp116, 0x53990d2dUL, r34_enter },   /* R34.BIH */
    { 0x013b, sp117, 0xb20d2c59UL, r24_leave },   /* R34.BIH */
    { 0x0146, sp118, 0x4e0b3d0aUL, script_nop },   /* R34.BIH */
    { 0x002c, sp119, 0x4e0b3d0aUL, script_nop },   /* R35.BIH */
    { 0x00cc, sp120, 0x9192597fUL, r36_00cc },   /* R36.BIH */
    { 0x00fa, sp121, 0x4e0b3d0aUL, script_nop },   /* R36.BIH */
    { 0x00fb, sp122, 0x6c116493UL, r4_leave },   /* R36.BIH */
    { 0x00ab, sp123, 0x3894ca4cUL, r40_00ab },   /* R40.BIH */
    { 0x00bc, sp124, 0xbbbeff19UL, r40_00bc },   /* R40.BIH */
    { 0x00d1, sp125, 0xfe6861adUL, r40_00d1 },   /* R40.BIH */
    { 0x00ed, sp126, 0xad208b79UL, r40_00ed },   /* R40.BIH */
    { 0x0184, sp127, 0x4e0b3d0aUL, script_nop },   /* R40.BIH */
    { 0x0185, sp128, 0x444daef2UL, r4_leave },   /* R40.BIH */
    { 0x0190, sp129, 0x4e0b3d0aUL, script_nop },   /* R40.BIH */
    { 0x0081, sp130, 0xe25a5c62UL, r41_0081 },   /* R41.BIH */
    { 0x00b2, sp131, 0x82c783eeUL, r41_enter },   /* R41.BIH */
    { 0x00c9, sp132, 0x20503c3cUL, r41_leave },   /* R41.BIH */
    { 0x00e0, sp133, 0x4e0b3d0aUL, script_nop },   /* R41.BIH */
    { 0x0033, sp134, 0x83674460UL, r42_enter },   /* R42.BIH */
    { 0x0040, sp135, 0x4e0b3d0aUL, script_nop },   /* R42.BIH */
    { 0x0041, sp136, 0x4e0b3d0aUL, script_nop },   /* R42.BIH */
    { 0x0128, sp137, 0xff1cc12cUL, r44_0128 },   /* R44.BIH */
    { 0x021d, sp138, 0x4c39a034UL, r44_021d },   /* R44.BIH */
    { 0x022b, sp139, 0xc7707410UL, r44_022b },   /* R44.BIH */
    { 0x0230, sp140, 0x79397f8fUL, r44_0230 },   /* R44.BIH */
    { 0x032e, sp141, 0x4e0b3d0aUL, script_nop },   /* R44.BIH */
    { 0x032f, sp142, 0x206bd8b6UL, r4_leave },   /* R44.BIH */
    { 0x033a, sp143, 0x4e0b3d0aUL, script_nop },   /* R44.BIH */
    { 0x0050, sp144, 0xdb7c4a17UL, r45_enter },   /* R45.BIH */
    { 0x005e, sp145, 0x9d4a68beUL, r45_leave },   /* R45.BIH */
    { 0x0069, sp146, 0x4e0b3d0aUL, script_nop },   /* R45.BIH */
    { 0x008a, sp147, 0x86b25873UL, r46_008a },   /* R46.BIH */
    { 0x01db, sp148, 0xf7ca6522UL, r46_01db },   /* R46.BIH */
    { 0x0214, sp149, 0xe0bee90aUL, r46_0214 },   /* R46.BIH */
    { 0x023d, sp150, 0x4e0b3d0aUL, script_nop },   /* R46.BIH */
    { 0x023e, sp151, 0xfb90fa44UL, r46_leave },   /* R46.BIH */
    { 0x0258, sp152, 0x4e0b3d0aUL, script_nop },   /* R46.BIH */
    { 0x0065, sp153, 0xb5a6fe93UL, r50_0065 },   /* R50.BIH */
    { 0x00ab, sp154, 0xb0e32789UL, r50_enter },   /* R50.BIH */
    { 0x00d3, sp155, 0x463c99bcUL, r50_leave },   /* R50.BIH */
    { 0x00ec, sp156, 0x4f80bbf3UL, r50_tick },   /* R50.BIH */
    { 0x00b0, sp157, 0x2ab577efUL, r52_00b0 },   /* R52.BIH */
    { 0x00fd, sp158, 0xe78eaf4eUL, r52_00fd },   /* R52.BIH */
    { 0x011d, sp159, 0x29cc41e7UL, r52_011d },   /* R52.BIH */
    { 0x013f, sp160, 0x050e9398UL, r52_013f },   /* R52.BIH */
    { 0x0170, sp161, 0x4e0b3d0aUL, script_nop },   /* R52.BIH */
    { 0x0171, sp162, 0xa5b784eeUL, r4_leave },   /* R52.BIH */
    { 0x017c, sp163, 0x4e0b3d0aUL, script_nop },   /* R52.BIH */
    { 0x00ad, sp164, 0xe0050fc2UL, r53_00ad },   /* R53.BIH */
    { 0x00d6, sp165, 0xc0f3b91cUL, r53_00d6 },   /* R53.BIH */
    { 0x00f0, sp166, 0x7805c310UL, r53_00f0 },   /* R53.BIH */
    { 0x0142, sp167, 0x17b8eb36UL, r53_enter },   /* R53.BIH */
    { 0x0175, sp168, 0x911bf392UL, r53_leave },   /* R53.BIH */
    { 0x0180, sp169, 0x4e0b3d0aUL, script_nop },   /* R53.BIH */
    { 0x0077, sp170, 0xf350b39dUL, r56_0077 },   /* R56.BIH */
    { 0x00d5, sp171, 0xed48fbcfUL, r56_enter },   /* R56.BIH */
    { 0x00f5, sp172, 0xfd2fe927UL, r24_leave },   /* R56.BIH */
    { 0x0100, sp173, 0x4e0b3d0aUL, script_nop },   /* R56.BIH */
    { 0x002a, sp174, 0xc1161d47UL, r57_enter },   /* R57.BIH */
    { 0x0038, sp175, 0x4e0b3d0aUL, script_nop },   /* R57.BIH */
    { 0x0039, sp176, 0x7aca99f6UL, r57_tick },   /* R57.BIH */
    { 0x009d, sp177, 0x6fc56406UL, db1_009d },   /* DB1.BIH */
    { 0x00b8, sp178, 0x6440eecaUL, db2_00b8 },   /* DB2.BIH */
    { 0x0127, sp179, 0xf9472dbaUL, db2_0127 },   /* DB2.BIH */
    { 0x00eb, sp180, 0x85b2714aUL, db3_00eb },   /* DB3.BIH */
    { 0x0110, sp181, 0x1e3f76dfUL, db3_0110 },   /* DB3.BIH */
    { 0x0115, sp182, 0x3df04396UL, db3_0115 },   /* DB3.BIH */
    { 0x0097, sp183, 0x860fd498UL, db4_0097 },   /* DB4.BIH */
    { 0x017d, sp184, 0x67c238e2UL, db4_017d },   /* DB4.BIH */
    { 0x0182, sp185, 0x2d521ab1UL, db4_0182 },   /* DB4.BIH */
    { 0x00d0, sp186, 0x3f82be9eUL, db5_00d0 },   /* DB5.BIH */
    { 0x0100, sp187, 0x5f400baaUL, db5_0100 },   /* DB5.BIH */
    { 0x0103, sp188, 0xd1fe480dUL, db5_0103 },   /* DB5.BIH */
    { 0x0106, sp189, 0x20a00db7UL, db5_0106 },   /* DB5.BIH */
    { 0x0208, sp190, 0x536f14b3UL, db5_0208 },   /* DB5.BIH */
    { 0x00e5, sp191, 0x9d49f1a7UL, db6_00e5 },   /* DB6.BIH */
    { 0x027c, sp192, 0xc546bad8UL, db12_027c },   /* DB12.BIH */
    { 0x028b, sp193, 0xb4b946e3UL, db12_028b },   /* DB12.BIH */
    { 0x01c2, sp194, 0x9b8ef69fUL, db17_01c2 },   /* DB17.BIH */
    { 0x0235, sp195, 0x96de24c0UL, db18_0235 },   /* DB18.BIH */
    { 0x0249, sp196, 0x66952c20UL, db18_0249 },   /* DB18.BIH */
    { 0x0252, sp197, 0xca34451eUL, db18_0252 },   /* DB18.BIH */
    { 0x025b, sp198, 0xe1808aa0UL, db18_025b },   /* DB18.BIH */
    { 0x0294, sp199, 0xbbeb8f43UL, db18_0294 },   /* DB18.BIH */
    { 0x02a7, sp200, 0x58ee5cc3UL, db18_02a7 },   /* DB18.BIH */
    { 0x02ba, sp201, 0x2abba7c3UL, db18_02ba },   /* DB18.BIH */
    { 0x00a7, sp202, 0x8c57b77bUL, db21_00a7 },   /* DB21.BIH */
    { 0x00fc, sp203, 0x889980b0UL, db21_00fc },   /* DB21.BIH */
    { 0x0120, sp204, 0x1c5e7097UL, db21_0120 },   /* DB21.BIH */
    { 0x0144, sp205, 0xe5ea3a82UL, db21_0144 },   /* DB21.BIH */
    { 0x005c, sp206, 0x613dbb52UL, db25_005c },   /* DB25.BIH */
    { 0x01e4, sp207, 0xbd7834a6UL, db25_01e4 },   /* DB25.BIH */
    { 0x00a7, sp208, 0x4e0b3d0aUL, script_nop },   /* DB28.BIH */
    { 0x00b7, sp209, 0x4e0b3d0aUL, script_nop },   /* DB28.BIH */
    { 0x00bc, sp210, 0x4e0b3d0aUL, script_nop },   /* DB28.BIH */
    { 0x00bd, sp211, 0x4e0b3d0aUL, script_nop },   /* DB28.BIH */
    { 0x00be, sp212, 0x4e0b3d0aUL, script_nop },   /* DB28.BIH */
    { 0x00d0, sp213, 0x4e0b3d0aUL, script_nop },   /* DB28.BIH */
    { 0x0232, sp214, 0x96de24c0UL, db18_0235 },   /* DB30.BIH */
    { 0x0246, sp215, 0xae4faf65UL, db30_0246 },   /* DB30.BIH */
    { 0x024f, sp216, 0xa33e9bf5UL, db30_024f },   /* DB30.BIH */
    { 0x0258, sp217, 0x6579949cUL, db30_0258 },   /* DB30.BIH */
    { 0x0261, sp218, 0xdecd1564UL, db30_0261 },   /* DB30.BIH */
    { 0x029a, sp219, 0xf5601f22UL, db30_029a },   /* DB30.BIH */
    { 0x02ad, sp220, 0xdac7ba86UL, db30_02ad },   /* DB30.BIH */
    { 0x02c0, sp221, 0xd39b00b2UL, db30_02c0 },   /* DB30.BIH */
    { 0x00e7, sp222, 0x4fe4ac8eUL, db32_00e7 },   /* DB32.BIH */
    { 0x00f4, sp223, 0x86cc66e4UL, db32_00f4 },   /* DB32.BIH */
    { 0x0101, sp224, 0xba9a0ceaUL, db32_0101 },   /* DB32.BIH */
    { 0x010e, sp225, 0x67dba08fUL, db32_010e },   /* DB32.BIH */
    { 0x011b, sp226, 0x2fef8af4UL, db32_011b },   /* DB32.BIH */
    { 0x004e, sp227, 0x4d7a628aUL, db34_004e },   /* DB34.BIH */
};
/* END GENERATED */

#define N_NATIVES (sizeof natives / sizeof natives[0])

/* FNV-1a of the block's bytes in span: (start, length) pairs, then 0. */
static u32 code_sum(const unsigned char *blk, const u16 *span)
{
    u32 h = 0x811c9dc5UL;
    unsigned i;

    for (; span[0] != 0; span += 2)
        for (i = 0; i < span[1]; i++)
            h = (h ^ blk[span[0] + i]) * 0x01000193UL;
    return h & 0xffffffffUL;
}

/* The C version of the code at off in blk, or 0. */
static void (*native_at(unsigned char *blk, u16 off))(unsigned char *)
{
    unsigned i;

    for (i = 0; i < N_NATIVES; i++)
        if (natives[i].off == off && code_sum(blk, natives[i].span) == natives[i].sum)
            return natives[i].fn;
    return 0;
}

/* Run the code at offset off of the block at blk. */
void script_call(unsigned char *blk, u16 off)
{
    static int emulate = -1;
    static int told;
    void (*fn)(unsigned char *);

    if (emulate < 0)
        emulate = getenv("NEURO_EMULATE_SCRIPTS") != 0;
    if (!emulate && (fn = native_at(blk, off)) != 0) {
        fn(blk);
        return;
    }
    if (!emulate && !told) {
        told = 1;
        printf("scripts: no C version of the code at %04X; interpreting it\n", off);
    }
    cpu_run((u16)(DS_OFF(blk) + off));
}

#ifdef SCRIPTS_TEST
/* tests/scripts: the table, and the C version of the code at off. */
int script_test_count(void)
{
    return (int)N_NATIVES;
}

u16 script_test_entry(int i, unsigned char *blk, void (**fn)(unsigned char *))
{
    *fn = code_sum(blk, natives[i].span) == natives[i].sum ? natives[i].fn : 0;
    return natives[i].off;
}

/* whether entry i's C version fixes a bug of the original (r26_00bc:
   say_tbl[0] = -1 instead of a word through the caller's SI) */
int script_test_fixed(int i)
{
    return natives[i].fn == r26_00bc;
}

/* whether the code that entry i runs has an instruction the interpreter
   does not (int: the tick waits) */
int script_test_native_only(int i)
{
    return natives[i].fn == db18_0235;
}
#endif

#endif
