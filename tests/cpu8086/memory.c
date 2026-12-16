/* Memory, string, stack and trap tests of src/common/cpu8086.c. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <sys/mman.h>

unsigned char dos_image[0x20000] __attribute__((aligned(65536)));
unsigned char *const ds_base = dos_image + 0x10000;
__asm__(".globl ds_arena\n.set ds_arena, dos_image + 0x10000\n");

int compat_printf(const char *fmt, ...)
{
    va_list ap; int n;
    va_start(ap, fmt); n = vprintf(fmt, ap); va_end(ap);
    return n;
}

static int handler_calls;
static int h_args[5];
short site_result;
static int ticks, frames;
int bios_ticks(void) { return ticks; }
void plat_wait_frame(void) { frames++; }
void site_handler(int cmd, unsigned a, int b, int c, int d)
{
    handler_calls++;
    h_args[0] = cmd; h_args[1] = (int)a; h_args[2] = b; h_args[3] = c; h_args[4] = d;
    site_result = (short)(0x4321 + cmd);
}

void cpu_run(unsigned short off);

static long fails;
#define CHECK(cond, ...) do { if (!(cond)) { if (++fails <= 30) { printf(__VA_ARGS__); printf("\n"); } } } while (0)

static unsigned rnd(unsigned n) { return (unsigned)random() % n; }
static uint16_t rd16(unsigned off) { return ds_base[off & 0xffff] | ds_base[(off + 1) & 0xffff] << 8; }

/* code is put at 0x100; results at 0x20.. */
static unsigned char *pc;
static void emit(int n, ...)
{
    va_list ap; int i;
    va_start(ap, n);
    for (i = 0; i < n; i++) *pc++ = (unsigned char)va_arg(ap, int);
    va_end(ap);
}
static void emit16(unsigned v) { emit(2, v & 0xff, v >> 8); }
static void set_reg(int r, unsigned v) { emit(1, 0xb8 + r); emit16(v); }
static void store_reg(int r, unsigned at) { emit(2, 0x89, r << 3 | 6); emit16(at); }
static void finish(void) { emit(1, 0xcb); cpu_run(0x100); }
static void begin(void) { pc = ds_base + 0x100; }

static int bad_area(unsigned ea)
{
    ea &= 0xffff;
    return ea < 0x300 || (ea >= 0xcb00 && ea < 0xd500) || ea >= 0xfffe;
}

/* every ModRM addressing mode, as a load (8b) and a store (89) */
static void test_ea(void)
{
    static const char *names[8] = {"bx+si","bx+di","bp+si","bp+di","si","di","bp","bx"};
    int mod, rm, i, k;

    for (k = 0; k < 20000; k++) {
        unsigned bx = random() & 0xffff, si = random() & 0xffff, di = random() & 0xffff, bp = random() & 0xffff;
        unsigned disp, ea = 0, base;
        unsigned v;

        mod = rnd(3); rm = rnd(8);
        disp = mod == 1 ? (unsigned)(int8_t)random() : (unsigned)(random() & 0xffff);
        switch (rm) {
        case 0: base = bx + si; break;
        case 1: base = bx + di; break;
        case 2: base = bp + si; break;
        case 3: base = bp + di; break;
        case 4: base = si; break;
        case 5: base = di; break;
        case 6: base = mod == 0 ? 0 : bp; break;
        default: base = bx; break;
        }
        ea = (mod == 0 && rm == 6) ? disp : (base + (mod ? disp : 0));
        if (mod == 0 && rm == 6) ea = disp & 0xffff;
        if (bad_area(ea) || bad_area(ea + 1)) { k--; continue; }
        for (i = 0; i < 2; i++) {       /* 0: load, 1: store */
            unsigned val = random() & 0xffff;

            begin();
            set_reg(3, bx); set_reg(6, si); set_reg(7, di); set_reg(5, bp);
            if (i) set_reg(0, val);
            if (i && rand() % 2) emit(1, 0x26 + 8 * rnd(4));   /* segment prefix */
            emit(2, i ? 0x89 : 0x8b, (mod << 6) | (0 << 3) | rm);
            if (mod == 1) emit(1, disp & 0xff);
            else if (mod == 2 || (mod == 0 && rm == 6)) emit16(disp);
            store_reg(0, 0x20);
            v = rd16(ea);
            finish();
            if (!i)
                CHECK(rd16(0x20) == v, "load mod%d [%s] ea %04x: got %04x want %04x", mod, names[rm], ea & 0xffff, rd16(0x20), v);
            else
                CHECK(rd16(ea) == val, "store mod%d [%s] ea %04x: got %04x want %04x", mod, names[rm], ea & 0xffff, rd16(ea), val);
        }
    }
}

/* string ops against the host CPU (esi/edi forms, buffer below 4 GB) */
static unsigned char snap[0x10000], after_n[0x10000];
static unsigned char *xcode;
struct regs { uint32_t ax, cx, si, di, fl; } in, nat;

static void test_strings(void)
{
    static const unsigned char ops[] = {0xa4,0xa5,0xa6,0xa7,0xaa,0xab,0xac,0xad,0xae,0xaf};
    int k;

    if ((uintptr_t)ds_base > 0xffff0000u) { printf("strings: buffer above 4 GB, skipped\n"); return; }
    for (k = 0; k < 30000; k++) {
        unsigned op = ops[rnd(sizeof ops)];
        int rep = rnd(3), df = rnd(2);
        unsigned char *p;
        unsigned si = 0x2000 + rnd(0x8000), di = 0x2000 + rnd(0x8000), cx = rnd(4) ? rnd(40) : 0;
        unsigned ax = random() & 0xffff, fl = 0x0002 | (random() & 0x08d5) | (df ? 0x400 : 0);
        int j;

        /* make compares sometimes run long */
        if (rnd(2)) memcpy(ds_base + di - (df ? 80 : 0), ds_base + si - (df ? 80 : 0), 80);
        memcpy(snap, ds_base, sizeof snap);

        /* native */
        p = xcode;
        *p++ = 0x56; *p++ = 0x57;                       /* push rsi; push rdi */
        *p++ = 0xbe; { uint32_t v = (uint32_t)(uintptr_t)ds_base + si; memcpy(p, &v, 4); p += 4; }
        *p++ = 0xbf; { uint32_t v = (uint32_t)(uintptr_t)ds_base + di; memcpy(p, &v, 4); p += 4; }
        *p++ = 0xb9; { uint32_t v = cx; memcpy(p, &v, 4); p += 4; }
        *p++ = 0xb8; { uint32_t v = ax; memcpy(p, &v, 4); p += 4; }
        *p++ = 0x68; { uint32_t v = fl; memcpy(p, &v, 4); p += 4; }
        *p++ = 0x9d;
        if (rep) *p++ = rep == 1 ? 0xf3 : 0xf2;
        *p++ = 0x67;
        if (op & 1) *p++ = 0x66;
        *p++ = op;
        *p++ = 0x9c;
        *p++ = 0x49; *p++ = 0xb8; { uint64_t a = (uintptr_t)&nat; memcpy(p, &a, 8); p += 8; }
        *p++ = 0x41; *p++ = 0x89; *p++ = 0x00;          /* mov [r8], eax */
        *p++ = 0x41; *p++ = 0x89; *p++ = 0x48; *p++ = 4; /* mov [r8+4], ecx */
        *p++ = 0x41; *p++ = 0x89; *p++ = 0x70; *p++ = 8; /* mov [r8+8], esi */
        *p++ = 0x41; *p++ = 0x89; *p++ = 0x78; *p++ = 12; /* mov [r8+12], edi */
        *p++ = 0x58;                                    /* pop rax (flags) */
        *p++ = 0x41; *p++ = 0x89; *p++ = 0x40; *p++ = 16; /* mov [r8+16], eax */
        *p++ = 0xfc; *p++ = 0x5f; *p++ = 0x5e; *p++ = 0xc3;
        ((void (*)(void))xcode)();
        memcpy(after_n, ds_base, sizeof after_n);
        memcpy(ds_base, snap, sizeof snap);

        /* interpreter */
        begin();
        set_reg(0, fl); emit(2, 0x50, 0x9d);
        set_reg(1, cx); set_reg(6, si); set_reg(7, di); set_reg(0, ax);
        if (rep) emit(1, rep == 1 ? 0xf3 : 0xf2);
        if (rnd(2)) emit(1, 0x3e);
        emit(1, op);
        emit(1, 0x9c);
        store_reg(0, 0x20); store_reg(1, 0x22); store_reg(6, 0x24); store_reg(7, 0x26);
        emit(1, 0x58); store_reg(0, 0x28);
        finish();
        {
            unsigned mask = (op & ~1) == 0xa6 || (op & ~1) == 0xae ? 0x08d5 : 0;
            int same_mem = 1;

            for (j = 0x300; j < 0xcb00; j++)
                if (ds_base[j] != after_n[j]) { same_mem = 0; break; }
            CHECK(rd16(0x20) == (nat.ax & 0xffff) && rd16(0x22) == (nat.cx & 0xffff)
                  && rd16(0x24) == (nat.si & 0xffff) && rd16(0x26) == (nat.di & 0xffff)
                  && !((rd16(0x28) ^ nat.fl) & mask) && same_mem,
                  "string %s%02x df%d cx %u si %04x di %04x: cpu ax %04x cx %04x si %04x di %04x fl %04x mem %d / x86 ax %04x cx %04x si %04x di %04x fl %04x",
                  rep == 1 ? "rep " : rep == 2 ? "repne " : "", op, df, cx, si, di,
                  rd16(0x20), rd16(0x22), rd16(0x24), rd16(0x26), rd16(0x28) & mask, same_mem,
                  nat.ax & 0xffff, nat.cx & 0xffff, nat.si & 0xffff, nat.di & 0xffff, nat.fl & mask);
        }
        memcpy(ds_base, snap, sizeof snap);
    }
}

/* calls, returns, the stack, the trap */
static void test_flow(void)
{
    unsigned char *sub;

    /* near call/ret, push/pop forms, ret imm */
    begin();
    set_reg(0, 0x1234);
    emit(1, 0x50);                          /* push ax */
    emit(3, 0xe8, 0x20, 0x00);              /* call +0x20 */
    emit(1, 0x5b);                          /* pop bx: the 1234 again */
    store_reg(3, 0x20);
    store_reg(0, 0x22);                     /* ax as the sub left it */
    emit(4, 0x89, 0x26, 0x24, 0x00);        /* mov [24], sp */
    sub = ds_base + 0x107 + 0x20;           /* the call's target */
    sub[0] = 0xb8; sub[1] = 0x78; sub[2] = 0x56; sub[3] = 0xc3;   /* mov ax, 5678; ret */
    finish();
    CHECK(rd16(0x20) == 0x1234, "near call/ret: bx %04x", rd16(0x20));
    CHECK(rd16(0x22) == 0x5678, "near call: ax %04x", rd16(0x22));
    CHECK(rd16(0x24) == 0xd400 - 4, "sp after near call/ret: %04x", rd16(0x24));

    /* the trap: the five words on the stack reach site_handler */
    begin();
    emit(3, 0xe8, 0x01, 0x00); emit(1, 0x90); emit(1, 0x5b);   /* where am I */
    emit(4, 0x81, 0xeb, 0x03, 0x01);        /* sub bx, 0x103: bx = 0 */
    {
        int i;
        for (i = 5; i >= 1; i--) { set_reg(0, 0x1110 * i + (i == 2 ? 0x8000 : 0)); emit(1, 0x50); }
    }
    emit(4, 0xff, 0x9f, 0x40, 0x00);        /* call far [bx+40] */
    emit(3, 0x83, 0xc4, 0x0a);              /* add sp, 10 */
    emit(4, 0x89, 0x26, 0x24, 0x00);
    ds_base[0x40] = 0; ds_base[0x41] = 0; ds_base[0x42] = 0xff; ds_base[0x43] = 0xff;
    handler_calls = 0;
    finish();
    CHECK(handler_calls == 1, "trap: %d calls", handler_calls);
    CHECK(h_args[0] == 0x1110 && h_args[1] == 0x2220 + 0x8000 && h_args[2] == 0x3330
          && h_args[3] == 0x4440 && h_args[4] == 0x5550,
          "trap args %x %x %x %x %x", h_args[0], h_args[1], h_args[2], h_args[3], h_args[4]);
    CHECK(rd16(0x24) == 0xd400 - 4, "sp after trap: %04x", rd16(0x24));

    /* commands that set site_result return it in AX (as on DOS); others
       leave AX alone */
    {
        static const int cmds[2] = { 2, 3 };
        int k;

        for (k = 0; k < 2; k++) {
            begin();
            emit(3, 0xe8, 0x01, 0x00); emit(1, 0x90); emit(1, 0x5b);
            emit(4, 0x81, 0xeb, 0x03, 0x01);
            set_reg(0, cmds[k]); emit(1, 0x50);             /* push ax */
            emit(4, 0xff, 0x9f, 0x40, 0x00);                /* call far [bx+40] */
            store_reg(0, 0x22);                             /* ax on return */
            emit(3, 0x83, 0xc4, 0x02);                      /* add sp, 2 */
            ds_base[0x40] = 0; ds_base[0x41] = 0; ds_base[0x42] = 0xff; ds_base[0x43] = 0xff;
            finish();
            CHECK(rd16(0x22) == (k == 0 ? 0x4321 + 2 : cmds[k]), "trap %d: ax %04x after",
                  cmds[k], rd16(0x22));
        }
    }

    /* int 1Ah function 0: the BIOS clock in CX:DX, waiting a frame each
       call, and going up by at most one a call within a run */
    begin();
    set_reg(0, 0); emit(2, 0xcd, 0x1a);
    store_reg(1, 0x20); store_reg(2, 0x22);
    set_reg(0, 0); emit(2, 0xcd, 0x1a);
    store_reg(2, 0x24);
    ticks = 0x12345; frames = 0;
    finish();
    CHECK(rd16(0x20) == 1 && rd16(0x22) == 0x2345, "int 1Ah: %04x:%04x", rd16(0x20), rd16(0x22));
    CHECK(rd16(0x24) == 0x2345, "int 1Ah again: %04x", rd16(0x24));
    CHECK(frames == 2, "int 1Ah: %d frames waited", frames);
    begin();
    set_reg(0, 0); emit(2, 0xcd, 0x1a);
    emit(1, 0x52);                                      /* push dx */
    ticks += 50;
    set_reg(0, 0); emit(2, 0xcd, 0x1a);
    emit(1, 0x5b);                                      /* pop bx */
    store_reg(2, 0x22);
    finish();
    CHECK(rd16(0x22) == 0x2345 + 50, "int 1Ah, new run: %04x", rd16(0x22));

    /* far call to code in the arena and retf imm */
    begin();
    emit(1, 0x9a); emit16(0x200); emit16((unsigned)((ds_base - dos_image) >> 4));   /* call far dgroup:200 */
    emit(4, 0x89, 0x26, 0x24, 0x00);
    store_reg(0, 0x22);
    pc = ds_base + 0x200;
    set_reg(0, 0xbeef);
    emit(1, 0xcb);
    begin(); pc += 5 + 4 + 4;
    emit(1, 0xcb);
    finish();
    CHECK(rd16(0x22) == 0xbeef, "far call: ax %04x", rd16(0x22));
    CHECK(rd16(0x24) == 0xd400 - 4, "sp after far call: %04x", rd16(0x24));

    /* les, lds, lea, xchg mem, push/pop mem, inc mem */
    begin();
    ds_base[0x50] = 0x34; ds_base[0x51] = 0x12; ds_base[0x52] = 0x78; ds_base[0x53] = 0x56;
    emit(4, 0xc4, 0x3e, 0x50, 0x00);        /* les di, [50] */
    emit(2, 0x8c, 0xc0);                    /* mov ax, es */
    store_reg(0, 0x20); store_reg(7, 0x22);
    emit(2, 0x8c, 0xd8); emit(2, 0x8e, 0xc0); /* mov ax, ds; mov es, ax */
    set_reg(3, 0x1000); set_reg(6, 0x22);
    emit(3, 0x8d, 0x40, 0xfe);              /* lea ax, [bx+si-2] */
    store_reg(0, 0x26);
    emit(4, 0xff, 0x36, 0x50, 0x00);        /* push [50] */
    emit(4, 0x8f, 0x06, 0x54, 0x00);        /* pop [54] */
    emit(4, 0xff, 0x06, 0x54, 0x00);        /* inc word [54] */
    finish();
    CHECK(rd16(0x20) == 0x5678 && rd16(0x22) == 0x1234, "les: es %04x di %04x", rd16(0x20), rd16(0x22));
    CHECK(rd16(0x26) == 0x1020, "lea: %04x", rd16(0x26));
    CHECK(rd16(0x54) == 0x1235, "push/pop/inc mem: %04x", rd16(0x54));
}

int main(void)
{
    int i;

    xcode = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    srandom(7);
    for (i = 0; i < 0x10000; i++) ds_base[i] = (unsigned char)random();
    test_ea();
    printf("addressing: %ld failures\n", fails);
    fails = 0;
    test_strings();
    printf("strings: %ld failures\n", fails);
    fails = 0;
    test_flow();
    printf("flow: %ld failures\n", fails);
    return 0;
}
