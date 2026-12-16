/* Differential test of src/common/sound.c: the DOS music driver's own
 * code (sound.asm, from your unpacked NEURO.EXE, work/dos/neuro_image.bin)
 * runs in the 8086 interpreter beside the C version, each on its own copy
 * of the image; after every tick the speaker (timer 2's divisor and the
 * gate bits of port 61h) and the driver's voices must match.  Reads the
 * image at run time: nothing of the game is in this file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define IMAGE_MAX   0x60000
#define DS_BASE     0x45dc0             /* DGROUP in the image */
#define SND_SEG     0x16f2              /* the driver's data */
#define SND_CODE    0x1037              /* the driver's code */
#define PLAY_OFF    0x02c2              /* sound_play */
#define UPDATE_OFF  0x00a6              /* snd_update (near) */
#define STUB_OFF    0xff00              /* a far stub put in its code segment */
#define VOICES      0x2d                /* snd_voice: 4 voices of 30h */

unsigned char dos_image[IMAGE_MAX] __attribute__((aligned(16)));
unsigned char c_image[IMAGE_MAX];
__asm__(".globl ds_arena\n.set ds_arena, dos_image + 0x45dc0\n"
        ".globl snd_tick\n.set snd_tick, c_image + 0x16f20\n");

void cpu_run(unsigned short off);
int sound_tick(unsigned *div);
void sound_play(int song);

int compat_printf(const char *fmt, ...)
{
    va_list ap; int n;
    va_start(ap, fmt); n = vprintf(fmt, ap); va_end(ap);
    return n;
}
short site_result;
int bios_ticks(void) { return 0; }
void plat_wait_frame(void) {}
void site_handler(int cmd, unsigned a, int b, int c, int d)
{
    (void)cmd; (void)a; (void)b; (void)c; (void)d;
    printf("site_handler called\n");
    exit(2);
}
void plat_sound_lock(void) {}
void plat_sound_unlock(void) {}
void plat_sound_open(void) {}
void plat_sound_close(void) {}

/* the ports the driver uses */
static unsigned port61, div_latch, div_value;
static int div_high;

unsigned cpu_port_in(unsigned port, int word)
{
    (void)word;
    if (port == 0x61)
        return port61;
    printf("in from port %02x\n", port);
    exit(2);
}

void cpu_port_out(unsigned port, unsigned value, int word)
{
    (void)word;
    switch (port) {
    case 0x42:                          /* timer 2: low byte, then high */
        if (!div_high)
            div_latch = value & 0xff;
        else
            div_value = div_latch | (value & 0xff) << 8;
        div_high ^= 1;
        return;
    case 0x61:
        port61 = value & 0xff;
        return;
    case 0x40: case 0x43: case 0x20:    /* timer 0, mode, interrupt ack */
        return;
    }
    printf("out to port %02x\n", port);
    exit(2);
}

static unsigned char *ds(void) { return dos_image + DS_BASE; }

static void emit_play(int song)
{
    unsigned char *p = ds() + 0x100;

    *p++ = 0xb8; *p++ = song & 0xff; *p++ = song >> 8;  /* mov ax, song */
    *p++ = 0x50;                                        /* push ax */
    *p++ = 0x9a; *p++ = PLAY_OFF & 0xff; *p++ = PLAY_OFF >> 8;
    *p++ = SND_CODE & 0xff; *p++ = SND_CODE >> 8;       /* call far sound_play */
    *p++ = 0x83; *p++ = 0xc4; *p++ = 0x02;              /* add sp, 2 */
    *p++ = 0xcb;                                        /* retf */
    cpu_run(0x100);
}

static void tick_asm(void)
{
    unsigned char *p = ds() + 0x140;
    unsigned char *stub = dos_image + SND_CODE * 16 + STUB_OFF;
    unsigned rel = (UPDATE_OFF - (STUB_OFF + 3)) & 0xffff;

    stub[0] = 0xe8; stub[1] = rel & 0xff; stub[2] = rel >> 8;   /* call snd_update */
    stub[3] = 0xcb;                                             /* retf */
    *p++ = 0xb8; *p++ = SND_SEG & 0xff; *p++ = SND_SEG >> 8;    /* mov ax, seg */
    *p++ = 0x8e; *p++ = 0xd8;                                   /* mov ds, ax */
    *p++ = 0x9a; *p++ = STUB_OFF & 0xff; *p++ = STUB_OFF >> 8;
    *p++ = SND_CODE & 0xff; *p++ = SND_CODE >> 8;               /* call far stub */
    *p++ = 0xcb;
    cpu_run(0x140);
}

static long fails;

static int compare(long t, int song)
{
    unsigned div;
    int gate = sound_tick(&div);
    int agate = port61 & 3;
    const unsigned char *va = dos_image + SND_SEG * 16 + VOICES;
    const unsigned char *vc = c_image + SND_SEG * 16 + VOICES;

    tick_asm();
    agate = port61 & 3;
    if (gate != agate || (gate == 3 && div != div_value) || memcmp(va, vc, 0xc0)) {
        if (++fails <= 10) {
            int i;
            printf("song %d tick %ld: asm gate %d div %04x / C gate %d div %04x\n",
                   song, t, agate, div_value, gate, div);
            for (i = 0; i < 0xc0; i++)
                if (va[i] != vc[i]) {
                    printf("  voice %d byte %02x: asm %02x C %02x\n", i / 0x30, i % 0x30, va[i], vc[i]);
                    break;
                }
        }
        return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "work/dos/neuro_image.bin";
    long ticks = argc > 2 ? atol(argv[2]) : 20000, t, sounding = 0, total = 0;
    FILE *f = fopen(path, "rb");
    size_t n;
    int song, nsongs = 14;

    if (!f) {
        printf("test_sound: no %s (run tools/extract_dos.sh); skipped\n", path);
        return 0;
    }
    n = fread(dos_image, 1, IMAGE_MAX, f);
    fclose(f);
    if (n < SND_SEG * 16 + 0x2000) {
        printf("test_sound: %s is too short\n", path);
        return 2;
    }
    memcpy(c_image, dos_image, sizeof c_image);
    srand(1);
    for (song = 1; song <= nsongs + 1; song++) {
        int s = song <= nsongs ? song : 1;
        long sounded = 0;

        emit_play(s);
        sound_play(s);
        for (t = 0; t < ticks; t++) {
            if (song > nsongs && rand() % 400 == 0) {   /* the last run: switching songs */
                s = rand() % (nsongs + 1);
                emit_play(s);
                sound_play(s);
            }
            if (!compare(t, s))
                break;
            if ((port61 & 3) == 3)
                sounded++;
            total++;
        }
        sounding += sounded;
        printf("song %2d: %ld ticks, sounding %ld\n", song <= nsongs ? song : -1, t, sounded);
    }
    printf("%ld ticks compared, %ld sounding, %ld mismatches\n", total, sounding, fails);
    return fails != 0;
}
