/* cflags: /Zi */
#include "port.h"
/* cpu8086.c: an 8086 interpreter, for the machine code that room blocks and
 * site scripts carry (on DOS the game simply calls it).  Ports only.
 *
 * The 8086's memory is dos_image, the DOS program's load image: segment s,
 * offset o is byte s * 16 + o of it, and DGROUP, ds_arena, is the segment
 * (ds_arena - dos_image) / 16.  The code runs with CS, DS, SS and ES all
 * DGROUP, as on DOS, and the stack in the DOS program's stack segment,
 * which in a port nothing else uses.  It reaches the game in two ways:
 * the bytes of the arena (the state array, its own block), and far calls
 * through the address in its block's header, CPU_TRAP_SEG:0000, which call
 * site_handler with the five words on the stack.
 *
 * All of the 8086's integer instructions are here but the ones that need
 * hardware or DOS (in, out, int, hlt, wait, lock, esc) and the decimal
 * adjustments; meeting one of those, or more instructions than any of the
 * game's code runs, stops the game with a message.  The exception is int
 * 1Ah function 0, the BIOS clock, which two sites' scripts (DB18, DB30)
 * poll to wait three seconds. */

#ifndef PLAT_DOS

extern unsigned char dos_image[];
extern void site_handler(int cmd, unsigned a, int b, int c, int d);
extern i16 site_result;
extern i32 bios_ticks(void);
extern void plat_wait_frame(void);

#ifdef CPU_TEST_PORTS
/* Tests only (tests/sound): in and out go to the test's own ports. */
unsigned cpu_port_in(unsigned port, int word);
void cpu_port_out(unsigned port, unsigned value, int word);
#endif

#define CF 0x0001
#define PF 0x0004
#define AF 0x0010
#define ZF 0x0040
#define SF 0x0080
#define TF 0x0100
#define IF 0x0200
#define DF 0x0400
#define OF 0x0800

enum { AX, CX, DX, BX, SP, BP, SI, DI };
enum { ES, CS, SS, DS };

#define STACK_TOP  0xd400       /* DS:CC10-D40F: the DOS program's stack */
#define STACK_LOW  0xcc10
#define RET_SEG    0xfffe       /* cpu_run's return address: FFFE:0000 */
#define MAX_STEPS  10000000L

struct cpu {
    u16 r[8];
    u16 sr[4];
    u16 ip;
    u16 flags;
    /* the instruction being run */
    u16 start_cs, start_ip;
    int seg_override;           /* -1: none */
    int rep;                    /* 0, 0xf2 or 0xf3 */
    /* its ModRM byte, decoded */
    int mod, reg, rm;
    u16 ea_seg, ea_off;
    /* int 1Ah in this run: the tick count it last gave */
    int have_ticks;
    u32 ticks;
};

static unsigned mem_size(void)
{
    return (unsigned)((unsigned char *)ds_arena - dos_image) + 0x10000;
}

static void fault(struct cpu *c, const char *what)
{
    unsigned i, lin = (unsigned)c->start_cs * 16 + c->start_ip;

    printf("cpu8086: %s at %04X:%04X (", what, c->start_cs, c->start_ip);
    for (i = 0; i < 6 && lin + i < mem_size(); i++)
        printf("%s%02X", i ? " " : "", dos_image[lin + i]);
    printf(")\n");
    exit(1);
}

static unsigned char *at(struct cpu *c, u16 seg, u16 off)
{
    unsigned lin = ((unsigned)seg * 16 + off) & 0xfffff;

    if (lin >= mem_size())
        fault(c, "memory outside the image");
    return dos_image + lin;
}

static unsigned rd8(struct cpu *c, u16 seg, u16 off) { return *at(c, seg, off); }
static unsigned rd16(struct cpu *c, u16 seg, u16 off)
{
    return rd8(c, seg, off) | rd8(c, seg, (u16)(off + 1)) << 8;
}
static void wr8(struct cpu *c, u16 seg, u16 off, unsigned v) { *at(c, seg, off) = (unsigned char)v; }
static void wr16(struct cpu *c, u16 seg, u16 off, unsigned v)
{
    wr8(c, seg, off, v & 0xff);
    wr8(c, seg, (u16)(off + 1), v >> 8);
}

static unsigned fetch8(struct cpu *c) { return rd8(c, c->sr[CS], c->ip++); }
static unsigned fetch16(struct cpu *c)
{
    unsigned v = fetch8(c);
    return v | fetch8(c) << 8;
}

static void push(struct cpu *c, unsigned v)
{
    c->r[SP] -= 2;
    if (c->r[SP] < STACK_LOW)
        fault(c, "stack overflow");
    wr16(c, c->sr[SS], c->r[SP], v);
}

static unsigned pop(struct cpu *c)
{
    unsigned v = rd16(c, c->sr[SS], c->r[SP]);
    c->r[SP] += 2;
    return v;
}

/* 8-bit registers: AL CL DL BL AH CH DH BH */
static unsigned get_r8(struct cpu *c, int n)
{
    return n < 4 ? c->r[n] & 0xff : c->r[n - 4] >> 8;
}

static void set_r8(struct cpu *c, int n, unsigned v)
{
    if (n < 4)
        c->r[n] = (u16)((c->r[n] & 0xff00) | (v & 0xff));
    else
        c->r[n - 4] = (u16)((c->r[n - 4] & 0x00ff) | (v & 0xff) << 8);
}

/* ---- flags ---- */

static void set_flag(struct cpu *c, unsigned f, int on)
{
    if (on)
        c->flags |= f;
    else
        c->flags &= ~f;
}

static int parity(unsigned v)
{
    v &= 0xff;
    v ^= v >> 4;
    v ^= v >> 2;
    v ^= v >> 1;
    return !(v & 1);
}

static void flags_szp(struct cpu *c, unsigned r, int w)
{
    unsigned mask = w ? 0xffff : 0xff, sign = w ? 0x8000 : 0x80;

    set_flag(c, ZF, (r & mask) == 0);
    set_flag(c, SF, (r & sign) != 0);
    set_flag(c, PF, parity(r));
}

/* The eight arithmetic and logic operations of 00-3F, 80-83: add or adc
 * sbb and sub xor cmp.  Returns the result (cmp: unchanged a). */
static unsigned alu(struct cpu *c, int op, unsigned a, unsigned b, int w)
{
    unsigned mask = w ? 0xffff : 0xff, sign = w ? 0x8000 : 0x80;
    unsigned carry = c->flags & CF ? 1 : 0, r;

    a &= mask;
    b &= mask;
    switch (op) {
    case 0:     /* add */
    case 2:     /* adc */
        if (op == 0)
            carry = 0;
        r = a + b + carry;
        set_flag(c, CF, r > mask);
        set_flag(c, OF, ((a ^ r) & (b ^ r) & sign) != 0);
        set_flag(c, AF, ((a ^ b ^ r) & 0x10) != 0);
        break;
    case 3:     /* sbb */
    case 5:     /* sub */
    case 7:     /* cmp */
        if (op != 3)
            carry = 0;
        r = a - b - carry;
        set_flag(c, CF, b + carry > a);
        set_flag(c, OF, ((a ^ b) & (a ^ r) & sign) != 0);
        set_flag(c, AF, ((a ^ b ^ r) & 0x10) != 0);
        break;
    case 1:  r = a | b; goto logic;
    case 4:  r = a & b; goto logic;
    default: r = a ^ b;
    logic:
        set_flag(c, CF, 0);
        set_flag(c, OF, 0);
        set_flag(c, AF, 0);
        break;
    }
    flags_szp(c, r, w);
    return op == 7 ? a : r & mask;
}

static unsigned inc_dec(struct cpu *c, unsigned a, int dec, int w)
{
    unsigned keep = c->flags & CF;
    unsigned r = alu(c, dec ? 5 : 0, a, 1, w);

    c->flags = (u16)((c->flags & ~CF) | keep);
    return r;
}

/* Shifts and rotates of D0-D3: rol ror rcl rcr shl shr (sal) sar. */
static unsigned shift(struct cpu *c, int op, unsigned a, unsigned count, int w)
{
    unsigned mask = w ? 0xffff : 0xff, sign = w ? 0x8000 : 0x80;
    unsigned cf, i, orig;

    a &= mask;
    orig = a;
    count &= 0xff;              /* the 8086 does not limit the count */
    if (count == 0)
        return a;
    for (i = 0; i < count; i++) {
        switch (op) {
        case 0:     /* rol */
            cf = (a & sign) != 0;
            a = ((a << 1) | cf) & mask;
            break;
        case 1:     /* ror */
            cf = a & 1;
            a = (a >> 1) | (cf ? sign : 0);
            break;
        case 2:     /* rcl */
            cf = (a & sign) != 0;
            a = ((a << 1) | (c->flags & CF ? 1 : 0)) & mask;
            break;
        case 3:     /* rcr */
            cf = a & 1;
            a = (a >> 1) | (c->flags & CF ? sign : 0);
            break;
        case 4:     /* shl */
        case 6:
            cf = (a & sign) != 0;
            a = (a << 1) & mask;
            break;
        case 5:     /* shr */
            cf = a & 1;
            a >>= 1;
            break;
        default:    /* sar */
            cf = a & 1;
            a = (a >> 1) | (a & sign);
            break;
        }
        set_flag(c, CF, cf);
    }
    /* OF as for a count of 1 (the 8086 leaves it undefined otherwise) */
    switch (op) {
    case 0: case 2: case 4: case 6:     /* rol rcl shl: top bit changed */
        set_flag(c, OF, ((a & sign) != 0) != ((c->flags & CF) != 0));
        break;
    case 1: case 3:                     /* ror rcr: top two bits differ */
        set_flag(c, OF, ((a ^ (a << 1)) & sign) != 0);
        break;
    case 5:                             /* shr: the top bit it had */
        set_flag(c, OF, (orig & sign) != 0);
        break;
    default:                            /* sar */
        set_flag(c, OF, 0);
        break;
    }
    if (op >= 4)
        flags_szp(c, a, w);
    return a;
}

/* ---- operands ---- */

static void modrm(struct cpu *c)
{
    unsigned b = fetch8(c);
    u16 off = 0;
    int seg = DS;

    c->mod = b >> 6;
    c->reg = (b >> 3) & 7;
    c->rm = b & 7;
    if (c->mod == 3)
        return;
    switch (c->rm) {
    case 0: off = c->r[BX] + c->r[SI]; break;
    case 1: off = c->r[BX] + c->r[DI]; break;
    case 2: off = c->r[BP] + c->r[SI]; seg = SS; break;
    case 3: off = c->r[BP] + c->r[DI]; seg = SS; break;
    case 4: off = c->r[SI]; break;
    case 5: off = c->r[DI]; break;
    case 6:
        if (c->mod == 0)
            off = (u16)fetch16(c);
        else {
            off = c->r[BP];
            seg = SS;
        }
        break;
    case 7: off = c->r[BX]; break;
    }
    if (c->mod == 1)
        off += (u16)(signed char)fetch8(c);
    else if (c->mod == 2)
        off += (u16)fetch16(c);
    c->ea_off = off;
    c->ea_seg = c->sr[c->seg_override >= 0 ? c->seg_override : seg];
}

static unsigned get_rm(struct cpu *c, int w)
{
    if (c->mod == 3)
        return w ? c->r[c->rm] : get_r8(c, c->rm);
    return w ? rd16(c, c->ea_seg, c->ea_off) : rd8(c, c->ea_seg, c->ea_off);
}

static void set_rm(struct cpu *c, int w, unsigned v)
{
    if (c->mod == 3) {
        if (w)
            c->r[c->rm] = (u16)v;
        else
            set_r8(c, c->rm, v);
    } else if (w)
        wr16(c, c->ea_seg, c->ea_off, v);
    else
        wr8(c, c->ea_seg, c->ea_off, v);
}

static unsigned get_reg(struct cpu *c, int w)
{
    return w ? c->r[c->reg] : get_r8(c, c->reg);
}

static void set_reg(struct cpu *c, int w, unsigned v)
{
    if (w)
        c->r[c->reg] = (u16)v;
    else
        set_r8(c, c->reg, v);
}

static u16 data_seg(struct cpu *c)
{
    return c->sr[c->seg_override >= 0 ? c->seg_override : DS];
}

/* ---- jumps and calls ---- */

static int condition(struct cpu *c, int cc)
{
    int f = c->flags, r;

    switch (cc >> 1) {
    case 0: r = (f & OF) != 0; break;                       /* jo */
    case 1: r = (f & CF) != 0; break;                       /* jb */
    case 2: r = (f & ZF) != 0; break;                       /* je */
    case 3: r = (f & (CF | ZF)) != 0; break;                /* jbe */
    case 4: r = (f & SF) != 0; break;                       /* js */
    case 5: r = (f & PF) != 0; break;                       /* jp */
    case 6: r = ((f & SF) != 0) != ((f & OF) != 0); break;  /* jl */
    default: r = (f & ZF) || ((f & SF) != 0) != ((f & OF) != 0); break; /* jle */
    }
    return cc & 1 ? !r : r;
}

/* A far call (cs:ip pushed unless it is the trap). */
static void far_call(struct cpu *c, u16 seg, u16 off)
{
    if (seg == CPU_TRAP_SEG) {
        u16 sp = c->r[SP], s = c->sr[SS];

        int cmd = (i16)rd16(c, s, sp);

        site_handler(cmd, rd16(c, s, (u16)(sp + 2)),
                     (i16)rd16(c, s, (u16)(sp + 4)), (i16)rd16(c, s, (u16)(sp + 6)),
                     (i16)rd16(c, s, (u16)(sp + 8)));
        /* On DOS these commands end by storing site_result from AX, and
           site_handler returns with it still there; room code uses it. */
        switch (cmd) {
        case 1: case 2: case 5: case 8: case 9: case 10: case 11:
            c->r[AX] = (u16)site_result;
        }
        return;
    }
    push(c, c->sr[CS]);
    push(c, c->ip);
    c->sr[CS] = seg;
    c->ip = off;
}

/* ---- string instructions ---- */

static void string_op(struct cpu *c, unsigned op)
{
    int w = op & 1;
    int step = (c->flags & DF) ? -(1 + w) : 1 + w;
    unsigned a, b;

    for (;;) {
        if (c->rep && c->r[CX] == 0)
            return;
        switch (op & ~1) {
        case 0xa4:      /* movs */
            a = w ? rd16(c, data_seg(c), c->r[SI]) : rd8(c, data_seg(c), c->r[SI]);
            if (w)
                wr16(c, c->sr[ES], c->r[DI], a);
            else
                wr8(c, c->sr[ES], c->r[DI], a);
            c->r[SI] += step;
            c->r[DI] += step;
            break;
        case 0xa6:      /* cmps */
            a = w ? rd16(c, data_seg(c), c->r[SI]) : rd8(c, data_seg(c), c->r[SI]);
            b = w ? rd16(c, c->sr[ES], c->r[DI]) : rd8(c, c->sr[ES], c->r[DI]);
            alu(c, 7, a, b, w);
            c->r[SI] += step;
            c->r[DI] += step;
            break;
        case 0xaa:      /* stos */
            if (w)
                wr16(c, c->sr[ES], c->r[DI], c->r[AX]);
            else
                wr8(c, c->sr[ES], c->r[DI], c->r[AX]);
            c->r[DI] += step;
            break;
        case 0xac:      /* lods */
            if (w)
                c->r[AX] = (u16)rd16(c, data_seg(c), c->r[SI]);
            else
                set_r8(c, 0, rd8(c, data_seg(c), c->r[SI]));
            c->r[SI] += step;
            break;
        default:        /* scas */
            b = w ? rd16(c, c->sr[ES], c->r[DI]) : rd8(c, c->sr[ES], c->r[DI]);
            alu(c, 7, w ? c->r[AX] : c->r[AX] & 0xff, b, w);
            c->r[DI] += step;
            break;
        }
        if (!c->rep)
            return;
        c->r[CX]--;
        if ((op & ~1) == 0xa6 || (op & ~1) == 0xae) {
            if (c->rep == 0xf3 && !(c->flags & ZF))
                return;
            if (c->rep == 0xf2 && (c->flags & ZF))
                return;
        }
    }
}

/* ---- multiply and divide (F6, F7 /4-/7) ---- */

static void mul_div(struct cpu *c, int op, int w)
{
    unsigned v = get_rm(c, w);
    long a, q, r, d;
    unsigned long ua, uq, ur;

    switch (op) {
    case 4:     /* mul */
        if (w) {
            ua = (unsigned long)c->r[AX] * v;
            c->r[AX] = (u16)ua;
            c->r[DX] = (u16)(ua >> 16);
            set_flag(c, CF | OF, c->r[DX] != 0);
        } else {
            ua = (c->r[AX] & 0xff) * v;
            c->r[AX] = (u16)ua;
            set_flag(c, CF | OF, (ua >> 8) != 0);
        }
        break;
    case 5:     /* imul */
        if (w) {
            a = (long)(i16)c->r[AX] * (i16)v;
            c->r[AX] = (u16)a;
            c->r[DX] = (u16)((unsigned long)a >> 16);
            set_flag(c, CF | OF, a != (i16)a);
        } else {
            a = (long)(signed char)c->r[AX] * (signed char)v;
            c->r[AX] = (u16)a;
            set_flag(c, CF | OF, a != (signed char)a);
        }
        break;
    case 6:     /* div */
        if (v == 0)
            fault(c, "divide by zero");
        if (w) {
            ua = (unsigned long)c->r[DX] << 16 | c->r[AX];
            uq = ua / v;
            ur = ua % v;
            if (uq > 0xffff)
                fault(c, "divide overflow");
            c->r[AX] = (u16)uq;
            c->r[DX] = (u16)ur;
        } else {
            uq = c->r[AX] / v;
            ur = c->r[AX] % v;
            if (uq > 0xff)
                fault(c, "divide overflow");
            c->r[AX] = (u16)(ur << 8 | uq);
        }
        break;
    default:    /* idiv */
        if (v == 0)
            fault(c, "divide by zero");
        if (w) {
            a = (long)(i32)((u32)c->r[DX] << 16 | c->r[AX]);
            d = (i16)v;
            q = a / d;
            r = a % d;
            if (q > 32767 || q < -32768)
                fault(c, "divide overflow");
            c->r[AX] = (u16)q;
            c->r[DX] = (u16)r;
        } else {
            a = (i16)c->r[AX];
            d = (signed char)v;
            q = a / d;
            r = a % d;
            if (q > 127 || q < -128)
                fault(c, "divide overflow");
            c->r[AX] = (u16)((r & 0xff) << 8 | (q & 0xff));
        }
        break;
    }
}

/* ---- one instruction ---- */

static void step(struct cpu *c)
{
    unsigned op, v, w;
    u16 seg, off;

    c->start_cs = c->sr[CS];
    c->start_ip = c->ip;
    c->seg_override = -1;
    c->rep = 0;
    for (;;) {
        op = fetch8(c);
        if (op == 0x26 || op == 0x2e || op == 0x36 || op == 0x3e)
            c->seg_override = (op >> 3) & 3;
        else if (op == 0xf2 || op == 0xf3)
            c->rep = op;
        else
            break;
    }

    if (op < 0x40 && (op & 7) < 6) {            /* add ... cmp */
        int kind = op >> 3;

        w = op & 1;
        switch (op & 7) {
        case 0: case 1:                         /* rm, reg */
            modrm(c);
            v = alu(c, kind, get_rm(c, w), get_reg(c, w), w);
            if (kind != 7)
                set_rm(c, w, v);
            return;
        case 2: case 3:                         /* reg, rm */
            modrm(c);
            v = alu(c, kind, get_reg(c, w), get_rm(c, w), w);
            if (kind != 7)
                set_reg(c, w, v);
            return;
        case 4:                                 /* al, imm8 */
            v = alu(c, kind, c->r[AX] & 0xff, fetch8(c), 0);
            if (kind != 7)
                set_r8(c, 0, v);
            return;
        default:                                /* ax, imm16 */
            v = alu(c, kind, c->r[AX], fetch16(c), 1);
            if (kind != 7)
                c->r[AX] = (u16)v;
            return;
        }
    }
    if (op >= 0x40 && op <= 0x4f) {             /* inc, dec r16 */
        c->r[op & 7] = (u16)inc_dec(c, c->r[op & 7], op >= 0x48, 1);
        return;
    }
    if (op >= 0x50 && op <= 0x57) {             /* push r16 */
        v = c->r[op & 7];               /* push sp pushes the new sp on an 8086 */
        if ((op & 7) == SP)
            v -= 2;
        push(c, v);
        return;
    }
    if (op >= 0x58 && op <= 0x5f) {             /* pop r16 */
        v = pop(c);
        c->r[op & 7] = (u16)v;
        return;
    }
    if (op >= 0x70 && op <= 0x7f) {             /* jcc short */
        v = fetch8(c);
        if (condition(c, op & 15))
            c->ip += (u16)(signed char)v;
        return;
    }
    if (op >= 0x91 && op <= 0x97) {             /* xchg ax, r16 */
        v = c->r[AX];
        c->r[AX] = c->r[op & 7];
        c->r[op & 7] = (u16)v;
        return;
    }
    if (op >= 0xb0 && op <= 0xb7) {             /* mov r8, imm8 */
        set_r8(c, op & 7, fetch8(c));
        return;
    }
    if (op >= 0xb8 && op <= 0xbf) {             /* mov r16, imm16 */
        c->r[op & 7] = (u16)fetch16(c);
        return;
    }

    switch (op) {
    case 0x06: case 0x0e: case 0x16: case 0x1e:         /* push sreg */
        push(c, c->sr[(op >> 3) & 3]);
        return;
    case 0x07: case 0x17: case 0x1f:                    /* pop sreg */
        c->sr[(op >> 3) & 3] = (u16)pop(c);
        return;
    case 0x80: case 0x81: case 0x82: case 0x83:         /* alu rm, imm */
        w = op & 1;
        modrm(c);
        v = get_rm(c, w);
        {
            unsigned imm = op == 0x81 ? fetch16(c)
                         : op == 0x83 ? (u16)(signed char)fetch8(c) : fetch8(c);
            unsigned r = alu(c, c->reg, v, imm, w);

            if (c->reg != 7)
                set_rm(c, w, r);
        }
        return;
    case 0x84: case 0x85:                               /* test rm, reg */
        w = op & 1;
        modrm(c);
        alu(c, 4, get_rm(c, w), get_reg(c, w), w);
        return;
    case 0x86: case 0x87:                               /* xchg rm, reg */
        w = op & 1;
        modrm(c);
        v = get_rm(c, w);
        set_rm(c, w, get_reg(c, w));
        set_reg(c, w, v);
        return;
    case 0x88: case 0x89:                               /* mov rm, reg */
        w = op & 1;
        modrm(c);
        set_rm(c, w, get_reg(c, w));
        return;
    case 0x8a: case 0x8b:                               /* mov reg, rm */
        w = op & 1;
        modrm(c);
        set_reg(c, w, get_rm(c, w));
        return;
    case 0x8c:                                          /* mov rm, sreg */
        modrm(c);
        set_rm(c, 1, c->sr[c->reg & 3]);
        return;
    case 0x8d:                                          /* lea */
        modrm(c);
        if (c->mod == 3)
            fault(c, "lea of a register");
        c->r[c->reg] = c->ea_off;
        return;
    case 0x8e:                                          /* mov sreg, rm */
        modrm(c);
        c->sr[c->reg & 3] = (u16)get_rm(c, 1);
        return;
    case 0x8f:                                          /* pop rm */
        modrm(c);
        set_rm(c, 1, pop(c));
        return;
    case 0x90:                                          /* nop */
        return;
    case 0x98:                                          /* cbw */
        c->r[AX] = (u16)(i16)(signed char)c->r[AX];
        return;
    case 0x99:                                          /* cwd */
        c->r[DX] = (c->r[AX] & 0x8000) ? 0xffff : 0;
        return;
    case 0x9a:                                          /* call far imm */
        off = (u16)fetch16(c);
        seg = (u16)fetch16(c);
        far_call(c, seg, off);
        return;
    case 0x9c:                                          /* pushf */
        push(c, c->flags | 0xf002);
        return;
    case 0x9d:                                          /* popf */
        c->flags = (u16)(pop(c) & 0x0fd5);
        return;
    case 0x9e:                                          /* sahf */
        c->flags = (u16)((c->flags & 0xff00) | ((c->r[AX] >> 8) & 0xd5));
        return;
    case 0x9f:                                          /* lahf */
        c->r[AX] = (u16)((c->r[AX] & 0xff) | ((c->flags & 0xd5) | 2) << 8);
        return;
    case 0xa0:                                          /* mov al, [moffs] */
        set_r8(c, 0, rd8(c, data_seg(c), (u16)fetch16(c)));
        return;
    case 0xa1:
        c->r[AX] = (u16)rd16(c, data_seg(c), (u16)fetch16(c));
        return;
    case 0xa2:                                          /* mov [moffs], al */
        wr8(c, data_seg(c), (u16)fetch16(c), c->r[AX]);
        return;
    case 0xa3:
        wr16(c, data_seg(c), (u16)fetch16(c), c->r[AX]);
        return;
    case 0xa4: case 0xa5: case 0xa6: case 0xa7:
    case 0xaa: case 0xab: case 0xac: case 0xad: case 0xae: case 0xaf:
        string_op(c, op);
        return;
    case 0xa8:                                          /* test al, imm8 */
        alu(c, 4, c->r[AX], fetch8(c), 0);
        return;
    case 0xa9:                                          /* test ax, imm16 */
        alu(c, 4, c->r[AX], fetch16(c), 1);
        return;
    case 0xc2:                                          /* ret imm */
        v = fetch16(c);
        c->ip = (u16)pop(c);
        c->r[SP] += (u16)v;
        return;
    case 0xc3:                                          /* ret */
        c->ip = (u16)pop(c);
        return;
    case 0xc4: case 0xc5:                               /* les, lds */
        modrm(c);
        if (c->mod == 3)
            fault(c, "les/lds of a register");
        c->r[c->reg] = (u16)rd16(c, c->ea_seg, c->ea_off);
        c->sr[op == 0xc4 ? ES : DS] = (u16)rd16(c, c->ea_seg, (u16)(c->ea_off + 2));
        return;
    case 0xc6: case 0xc7:                               /* mov rm, imm */
        w = op & 1;
        modrm(c);
        set_rm(c, w, w ? fetch16(c) : fetch8(c));
        return;
    case 0xca:                                          /* retf imm */
        v = fetch16(c);
        c->ip = (u16)pop(c);
        c->sr[CS] = (u16)pop(c);
        c->r[SP] += (u16)v;
        return;
    case 0xcb:                                          /* retf */
        c->ip = (u16)pop(c);
        c->sr[CS] = (u16)pop(c);
        return;
    case 0xcd:                                          /* int */
        if (fetch8(c) == 0x1a && (c->r[AX] >> 8) == 0) {
            u32 t;

            /* The BIOS clock: CX:DX ticks, AL 0 (no midnight).  The code
               polls it until DX equals a count it worked out, as on a PC,
               where it goes up one at a time: so within one run it goes
               up by at most one a call, and each call waits for the next
               frame (under a tick) rather than spinning. */
            plat_wait_frame();
            t = (u32)bios_ticks();
            if (c->have_ticks && t > c->ticks + 1)
                t = c->ticks + 1;
            c->have_ticks = 1;
            c->ticks = t;
            c->r[CX] = (u16)(t >> 16);
            c->r[DX] = (u16)t;
            set_r8(c, 0, 0);
            return;
        }
        break;
    case 0xd0: case 0xd1: case 0xd2: case 0xd3:         /* shifts */
        w = op & 1;
        modrm(c);
        set_rm(c, w, shift(c, c->reg, get_rm(c, w), op >= 0xd2 ? c->r[CX] & 0xff : 1, w));
        return;
    case 0xd7:                                          /* xlat */
        set_r8(c, 0, rd8(c, data_seg(c), (u16)(c->r[BX] + (c->r[AX] & 0xff))));
        return;
    case 0xe0: case 0xe1: case 0xe2:                    /* loopnz, loopz, loop */
        v = fetch8(c);
        c->r[CX]--;
        if (c->r[CX] != 0 && (op == 0xe2 || (op == 0xe1) == ((c->flags & ZF) != 0)))
            c->ip += (u16)(signed char)v;
        return;
    case 0xe3:                                          /* jcxz */
        v = fetch8(c);
        if (c->r[CX] == 0)
            c->ip += (u16)(signed char)v;
        return;
    case 0xe8:                                          /* call near */
        v = fetch16(c);
        push(c, c->ip);
        c->ip += (u16)v;
        return;
    case 0xe9:                                          /* jmp near */
        v = fetch16(c);
        c->ip += (u16)v;
        return;
    case 0xea:                                          /* jmp far */
        off = (u16)fetch16(c);
        seg = (u16)fetch16(c);
        c->sr[CS] = seg;
        c->ip = off;
        return;
    case 0xeb:                                          /* jmp short */
        v = fetch8(c);
        c->ip += (u16)(signed char)v;
        return;
#ifdef CPU_TEST_PORTS
    case 0xe4: case 0xe5: case 0xec: case 0xed:         /* in */
        w = op & 1;
        v = op < 0xe8 ? fetch8(c) : c->r[DX];
        if (w)
            c->r[AX] = (u16)cpu_port_in(v, 1);
        else
            set_r8(c, 0, cpu_port_in(v, 0));
        return;
    case 0xe6: case 0xe7: case 0xee: case 0xef:         /* out */
        w = op & 1;
        v = op < 0xe8 ? fetch8(c) : c->r[DX];
        cpu_port_out(v, w ? c->r[AX] : c->r[AX] & 0xff, w);
        return;
#endif
    case 0xf5: c->flags ^= CF; return;                  /* cmc */
    case 0xf8: set_flag(c, CF, 0); return;              /* clc */
    case 0xf9: set_flag(c, CF, 1); return;              /* stc */
    case 0xfa: set_flag(c, IF, 0); return;              /* cli */
    case 0xfb: set_flag(c, IF, 1); return;              /* sti */
    case 0xfc: set_flag(c, DF, 0); return;              /* cld */
    case 0xfd: set_flag(c, DF, 1); return;              /* std */
    case 0xf6: case 0xf7:                               /* group 3 */
        w = op & 1;
        modrm(c);
        switch (c->reg) {
        case 0: case 1:                                 /* test rm, imm */
            alu(c, 4, get_rm(c, w), w ? fetch16(c) : fetch8(c), w);
            return;
        case 2:                                         /* not */
            set_rm(c, w, ~get_rm(c, w));
            return;
        case 3:                                         /* neg */
            v = get_rm(c, w);
            set_rm(c, w, alu(c, 5, 0, v, w));
            set_flag(c, CF, (v & (w ? 0xffff : 0xff)) != 0);
            return;
        default:
            mul_div(c, c->reg, w);
            return;
        }
    case 0xfe:                                          /* group 4 */
        modrm(c);
        if (c->reg > 1)
            break;
        set_rm(c, 0, inc_dec(c, get_rm(c, 0), c->reg, 0));
        return;
    case 0xff:                                          /* group 5 */
        modrm(c);
        switch (c->reg) {
        case 0: case 1:                                 /* inc, dec */
            set_rm(c, 1, inc_dec(c, get_rm(c, 1), c->reg, 1));
            return;
        case 2:                                         /* call near [rm] */
            v = get_rm(c, 1);
            push(c, c->ip);
            c->ip = (u16)v;
            return;
        case 3:                                         /* call far [rm] */
            if (c->mod == 3)
                break;
            off = (u16)rd16(c, c->ea_seg, c->ea_off);
            seg = (u16)rd16(c, c->ea_seg, (u16)(c->ea_off + 2));
            far_call(c, seg, off);
            return;
        case 4:                                         /* jmp near [rm] */
            c->ip = (u16)get_rm(c, 1);
            return;
        case 5:                                         /* jmp far [rm] */
            if (c->mod == 3)
                break;
            off = (u16)rd16(c, c->ea_seg, c->ea_off);
            c->sr[CS] = (u16)rd16(c, c->ea_seg, (u16)(c->ea_off + 2));
            c->ip = off;
            return;
        case 6:                                         /* push rm */
            push(c, get_rm(c, 1));
            return;
        }
        break;
    }
    fault(c, "an instruction the interpreter does not run");
}

/* ---- running code ---- */

/* Each cpu_run takes the stack from where the one that called it (through
 * site_handler) had got to.  A run left by longjmp leaves its entry behind;
 * runs whose C frames are gone are dropped (the C stack grows down). */
static struct {
    u16 sp;
    void *frame;
} runs[16];
static int nruns;

void cpu_run(u16 off)
{
    struct cpu c;
    long steps;
    u16 dgroup = (u16)(((unsigned char *)ds_arena - dos_image) >> 4);
    char here;

    while (nruns > 0 && (char *)runs[nruns - 1].frame <= &here)
        nruns--;
    if (nruns == (int)(sizeof runs / sizeof runs[0])) {
        printf("cpu8086: code calls code too deeply\n");
        exit(1);
    }
    memset(&c, 0, sizeof c);
    c.sr[CS] = c.sr[DS] = c.sr[SS] = c.sr[ES] = dgroup;
    c.r[SP] = nruns ? runs[nruns - 1].sp : STACK_TOP;
    c.flags = 0x0002 | IF;
    c.ip = off;
    c.start_cs = dgroup;
    c.start_ip = off;
    /* called far: returns with retf to RET_SEG:0000 */
    push(&c, RET_SEG);
    push(&c, 0);
    runs[nruns].frame = &here;
    nruns++;
    for (steps = 0; c.sr[CS] != RET_SEG; steps++) {
        if (steps == MAX_STEPS)
            fault(&c, "too many instructions (a loop that never ends?)");
        runs[nruns - 1].sp = c.r[SP];
        step(&c);
    }
    nruns--;
}

#endif
