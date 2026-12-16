/* Differential test of src/common/cpu8086.c against the host x86-64 CPU:
 * random register-form instructions run through cpu_run and natively (with
 * an operand-size prefix), comparing registers and the defined flags. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <sys/mman.h>

unsigned char dos_image[0x20000] __attribute__((aligned(65536)));
unsigned char *const ds_base = dos_image + 0x10000;
/* cpu8086.c wants ds_arena as an array symbol */
__asm__(".globl ds_arena\n.set ds_arena, dos_image + 0x10000\n");

int compat_printf(const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vprintf(fmt, ap);
    va_end(ap);
    return n;
}

short site_result;
int bios_ticks(void) { return 0; }
void plat_wait_frame(void) {}
void site_handler(int cmd, unsigned a, int b, int c, int d)
{
    (void)cmd; (void)a; (void)b; (void)c; (void)d;
}

void cpu_run(unsigned short off);

static const char *rn[8] = {"ax","cx","dx","bx","sp","bp","si","di"};

struct state { uint16_t r[8]; uint16_t flags; };

static unsigned rnd(unsigned n) { return (unsigned)random() % n; }
static uint16_t r16(void)
{
    switch (rnd(6)) {      /* edge values often */
    case 0: return 0;
    case 1: return 0xffff;
    case 2: return 0x8000;
    case 3: return 0x7fff;
    case 4: return (uint16_t)rnd(0x100);
    default: return (uint16_t)random();
    }
}

/* The instruction under test: 8086 bytes, x86-64 bytes, flags to compare */
struct insn { unsigned char a[8], n[12]; int alen, nlen; unsigned mask; char name[48]; };

#define ALL 0x0cd5      /* OF DF SF ZF AF PF CF */
#define NOAF (ALL & ~0x10)

static int wreg(void) { int r; do r = rnd(8); while (r == 4); return r; }

static void put(struct insn *t, int both, const unsigned char *b, int n)
{
    memcpy(t->a + t->alen, b, n);
    t->alen += n;
    if (both) {
        memcpy(t->n + t->nlen, b, n);
        t->nlen += n;
    }
}

static void gen(struct insn *t, struct state *s)
{
    unsigned char b[6];
    int k = rnd(14), w = rnd(2), op, r1, r2;

    memset(t, 0, sizeof *t);
    t->mask = ALL;
    r1 = w ? wreg() : (int)rnd(8);
    r2 = w ? wreg() : (int)rnd(8);
    if (w) t->n[t->nlen++] = 0x66;
    switch (k) {
    case 0:                                 /* alu r/m,reg or reg,r/m */
        op = rnd(8);
        b[0] = op << 3 | rnd(2) << 1 | w;
        b[1] = 0xc0 | r1 << 3 | r2;
        put(t, 1, b, 2);
        if (op == 1 || op == 4 || op == 6) t->mask = NOAF;
        sprintf(t->name, "alu%d w%d", op, w);
        break;
    case 1:                                 /* alu acc,imm */
        op = rnd(8);
        b[0] = op << 3 | 4 | w;
        b[1] = r16() & 0xff; b[2] = (unsigned char)random();
        put(t, 1, b, 2 + w);
        if (op == 1 || op == 4 || op == 6) t->mask = NOAF;
        sprintf(t->name, "alu%d acc w%d", op, w);
        break;
    case 2: {                               /* 80/81/82/83 */
        int o = w ? (rnd(2) ? 0x81 : 0x83) : (rnd(2) ? 0x80 : 0x82);
        op = rnd(8);
        b[0] = o; b[1] = 0xc0 | op << 3 | r1; b[2] = r16() & 0xff; b[3] = (unsigned char)random();
        t->a[t->alen++] = o;
        t->n[t->nlen++] = o == 0x82 ? 0x80 : o;
        put(t, 1, b + 1, o == 0x81 ? 3 : 2);
        if (op == 1 || op == 4 || op == 6) t->mask = NOAF;
        sprintf(t->name, "%02x/%d", o, op);
        break;
    }
    case 3:                                 /* test, xchg, mov reg forms */
        b[0] = (0x84 + 2 * rnd(4)) | w;
        b[1] = 0xc0 | r1 << 3 | r2;
        put(t, 1, b, 2);
        if (b[0] < 0x86) t->mask = NOAF;
        sprintf(t->name, "%02x", b[0]);
        break;
    case 4:                                 /* inc/dec */
        op = rnd(2);
        if (w && rnd(2)) {                  /* 40-4f: REX on x86-64 */
            t->a[t->alen++] = 0x40 | op << 3 | r1;
            b[0] = 0xff; b[1] = 0xc0 | op << 3 | r1;
            memcpy(t->n + t->nlen, b, 2); t->nlen += 2;
        } else {
            b[0] = 0xfe | w; b[1] = 0xc0 | op << 3 | r1;
            put(t, 1, b, 2);
        }
        sprintf(t->name, "%s w%d", op ? "dec" : "inc", w);
        break;
    case 5: {                               /* one-byte ops */
        static const unsigned char ops[] = {0x98,0x99,0x9e,0x9f,0xf5,0xf8,0xf9,0xfc,0xfd,0x90,0x91,0x93,0x96};
        b[0] = ops[rnd(sizeof ops)];
        if (b[0] == 0x98 || b[0] == 0x99 || (b[0] >= 0x91 && b[0] <= 0x97)) {
            if (!w) t->n[t->nlen++] = 0x66; /* word ops: always 66 */
        } else if (w)
            t->nlen--;                      /* no 66 */
        put(t, 1, b, 1);
        sprintf(t->name, "%02x", b[0]);
        break;
    }
    case 6:                                 /* test acc,imm */
        b[0] = 0xa8 | w; b[1] = r16() & 0xff; b[2] = (unsigned char)random();
        put(t, 1, b, 2 + w);
        t->mask = NOAF;
        sprintf(t->name, "test acc w%d", w);
        break;
    case 7: case 8: {                       /* shifts and rotates */
        int bycl = rnd(2), count;
        op = rnd(8);
        if (op == 6) op = 4;
        b[0] = 0xd0 | bycl << 1 | w; b[1] = 0xc0 | op << 3 | r1;
        if (bycl && r1 != 1 && !(r1 == 5 && !w)) {
            count = rnd(4) ? rnd(3) : rnd(32);
            s->r[1] = (s->r[1] & 0xff00) | count;
        } else if (bycl)
            count = s->r[1] & 0xff;
        else
            count = 1;
        if (bycl && count >= 32) {          /* x86-64 masks the count */
            count &= 31;
            s->r[1] = (s->r[1] & 0xff00) | count;
            if (r1 == 1 && !w) { b[1] = 0xc0 | op << 3 | 0; r1 = 0; }
        }
        put(t, 1, b, 2);
        if (count != 1) t->mask &= ~0x800;
        if (op >= 4) {
            t->mask &= ~0x10;
            if (count >= (w ? 16 : 8)) t->mask &= ~0x01;
        }
        if (op >= 4 && count == 0) t->mask = ALL;
        sprintf(t->name, "shift%d w%d n%d", op, w, count);
        break;
    }
    case 9: {                               /* f6/f7 group */
        op = rnd(6);
        if (op == 1) op = 0;
        if (op >= 4 && rnd(3)) op = 4 + rnd(4);
        b[0] = 0xf6 | w; b[1] = 0xc0 | op << 3 | r1;
        b[2] = r16() & 0xff; b[3] = (unsigned char)random();
        put(t, 1, b, op == 0 ? 3 + w : 2);
        t->mask = op == 0 ? NOAF : op >= 6 ? 0x400 : op >= 4 ? 0x0c01 : ALL;
        sprintf(t->name, "f6/%d w%d", op, w);
        break;
    }
    case 10: case 11:                       /* jcc +2 over mov dl,77 */
        b[0] = 0x70 | rnd(16); b[1] = 2; b[2] = 0xb2; b[3] = 0x77;
        put(t, 1, b, 4);
        if (w) t->nlen--, memmove(t->n, t->n + 1, t->nlen);
        sprintf(t->name, "j%02x", b[0]);
        break;
    case 12:                                /* loop*, jcxz */
        b[0] = 0xe0 | rnd(4); b[1] = 2; b[2] = 0xb2; b[3] = 0x77;
        if (rnd(2)) s->r[1] = (uint16_t)rnd(3);
        if (w) t->nlen--;
        t->n[t->nlen++] = 0x67;             /* use ecx: upper half is 0 */
        put(t, 1, b, 4);
        sprintf(t->name, "%02x", b[0]);
        break;
    default:                                /* xlat */
        b[0] = 0xd7;
        if (w) t->nlen--;
        put(t, 1, b, 1);
        s->r[3] = (s->r[3] & 0x7eff) | 0x1000;     /* clear of the test code */
        sprintf(t->name, "xlat");
        break;
    }
}

/* the native run */
typedef void (*fn_t)(void);
static unsigned char *code;
static struct state out_n;

static int div_ok(const struct insn *t, const struct state *s)
{
    unsigned char o = t->a[0], m = t->a[1];
    int r = m & 7, op = (m >> 3) & 7, w = o & 1;
    long a, q, d;

    if (o != 0xf6 && o != 0xf7) return 1;
    if (op < 6) return 1;
    d = w ? s->r[r] : (r < 4 ? s->r[r] & 0xff : s->r[r - 4] >> 8);
    if (op == 7) d = w ? (int16_t)d : (int8_t)d;
    if (d == 0) return 0;
    if (op == 6) {
        unsigned long ua = w ? ((unsigned long)s->r[2] << 16 | s->r[0]) : s->r[0];
        return ua / (unsigned long)d <= (w ? 0xffffUL : 0xffUL);
    }
    a = w ? (int32_t)((uint32_t)s->r[2] << 16 | s->r[0]) : (int16_t)s->r[0];
    q = a / d;
    return w ? (q >= -32768 && q <= 32767) : (q >= -128 && q <= 127);
}

static void run_native(const struct insn *t, const struct state *s)
{
    unsigned char *p = code;
    int i;

    *p++ = 0x53; *p++ = 0x55; *p++ = 0x56; *p++ = 0x57;    /* push rbx rbp rsi rdi */
    for (i = 0; i < 8; i++) {           /* mov r64, base (rbx = ds_arena | bx) */
        if (i == 4) continue;
        *p++ = 0x48; *p++ = 0xb8 + i;
        uint64_t v = i == 3 ? (uint64_t)(uintptr_t)ds_base : 0;
        memcpy(p, &v, 8); p += 8;
        *p++ = 0x66; *p++ = 0xb8 + i; memcpy(p, &s->r[i], 2); p += 2;
    }
    *p++ = 0x68; { uint32_t f = s->flags; memcpy(p, &f, 4); p += 4; }  /* push imm32 */
    *p++ = 0x9d;                                                         /* popfq */
    memcpy(p, t->n, t->nlen); p += t->nlen;
    *p++ = 0x49; *p++ = 0xb8; { uint64_t a = (uintptr_t)&out_n; memcpy(p, &a, 8); p += 8; } /* mov r8, &out */
    for (i = 0; i < 8; i++) {           /* mov [r8+2i], r16 */
        *p++ = 0x66; *p++ = 0x41; *p++ = 0x89; *p++ = 0x40 | i << 3; *p++ = 2 * i;
    }
    *p++ = 0x9c;                        /* pushfq */
    *p++ = 0x58;                        /* pop rax */
    *p++ = 0x66; *p++ = 0x41; *p++ = 0x89; *p++ = 0x40; *p++ = 16;     /* mov [r8+16], ax */
    *p++ = 0xfc;                        /* cld */
    *p++ = 0x5f; *p++ = 0x5e; *p++ = 0x5d; *p++ = 0x5b; *p++ = 0xc3;
    ((fn_t)code)();
}

static void run_interp(const struct insn *t, const struct state *s, struct state *o)
{
    unsigned char *p = ds_base + 0x100;
    int i;

    *p++ = 0xb8; memcpy(p, &s->flags, 2); p += 2;   /* mov ax, flags */
    *p++ = 0x50; *p++ = 0x9d;                       /* push ax; popf */
    for (i = 0; i < 8; i++) {
        if (i == 4) continue;
        *p++ = 0xb8 + i; memcpy(p, &s->r[i], 2); p += 2;
    }
    memcpy(p, t->a, t->alen); p += t->alen;
    for (i = 0; i < 8; i++) {           /* mov [20+2i], r16 */
        *p++ = 0x89; *p++ = i << 3 | 6; *p++ = 0x20 + 2 * i; *p++ = 0;
    }
    *p++ = 0x9c; *p++ = 0x58;           /* pushf; pop ax */
    *p++ = 0xa3; *p++ = 0x30; *p++ = 0; /* mov [30], ax */
    *p++ = 0xcb;                        /* retf */
    cpu_run(0x100);
    memcpy(o->r, ds_base + 0x20, 16);
    memcpy(&o->flags, ds_base + 0x30, 2);
}

int main(int argc, char **argv)
{
    long n = argc > 1 ? atol(argv[1]) : 200000, i, bad = 0, skipped = 0;
    struct insn t;
    struct state s, o;
    int j;

    int limit = argc > 3 ? atoi(argv[3]) : 25;

    srandom(argc > 2 ? atoi(argv[2]) : 1);
    code = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (code == MAP_FAILED) { perror("mmap"); return 2; }
    for (j = 0; j < 0x10000; j++)
        ds_base[j] = (unsigned char)random();
    for (i = 0; i < n; i++) {
        for (j = 0; j < 8; j++) s.r[j] = r16();
        s.flags = (uint16_t)(0x0002 | (random() & 0x0cd5));
        gen(&t, &s);
        if (!div_ok(&t, &s)) { skipped++; continue; }
        run_native(&t, &s);
        run_interp(&t, &s, &o);
        for (j = 0; j < 8; j++)
            if (j != 4 && o.r[j] != out_n.r[j]) break;
        if (j < 8 || ((o.flags ^ out_n.flags) & t.mask)) {
            if (++bad <= limit) {
                int k;
                printf("MISMATCH %-16s bytes", t.name);
                for (k = 0; k < t.alen; k++) printf(" %02x", t.a[k]);
                printf("\n  in  ");
                for (k = 0; k < 8; k++) if (k != 4) printf("%s=%04x ", rn[k], s.r[k]);
                printf("fl=%04x\n  cpu ", s.flags);
                for (k = 0; k < 8; k++) if (k != 4) printf("%s=%04x ", rn[k], o.r[k]);
                printf("fl=%04x\n  x86 ", o.flags & t.mask);
                for (k = 0; k < 8; k++) if (k != 4) printf("%s=%04x ", rn[k], out_n.r[k]);
                printf("fl=%04x (mask %04x)\n", out_n.flags & t.mask, t.mask);
            }
        }
    }
    printf("%ld tests, %ld mismatches, %ld divides skipped (would fault)\n", n - skipped, bad, skipped);
    return bad != 0;
}
