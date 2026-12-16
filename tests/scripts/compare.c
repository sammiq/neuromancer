/* Differential test of src/common/scripts.c: every routine of its table,
 * run from the same state in the C version and in the 8086 interpreter on
 * the block's own bytes, must leave the same data segment and make the same
 * calls to site_handler (command and the arguments it uses).
 *
 * Reads your unpacked NEURO.EXE image (work/dos/neuro_image.bin) and
 * resources (work/dos/res/dec) at run time: nothing of the game is in this
 * file.  The state from link_state up to the room-table pointer at +E4 is
 * randomised for each trial; site_handler's stand-in sets site_result and
 * changes a few state bytes, the same way in both runs. */
#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IMAGE_MAX   0x60000
#define DS_BASE     0x45dc0             /* DGROUP in the image */
#define LINK_STATE  0x4bae
#define STATE_LEN   0xe4                /* randomised: link_state+0..E3 */
#define ROOM_BUF    0xa8e8
#define TEXT_LINES  0x6a7c
#define STACK_LOW   0xcc10              /* the interpreter's stack */
#define STACK_TOP   0xd410
#define TRAP_SEG    0xffff

typedef unsigned short u16;

/* defined by the test's build (tools/test_scripts.sh), beside the game's
   variables, which lie in it */
extern unsigned char dos_image[IMAGE_MAX];
#define DS (dos_image + DS_BASE)

void cpu_run(u16 off);
int script_test_count(void);
u16 script_test_entry(int i, unsigned char *blk, void (**fn)(unsigned char *));
int script_test_native_only(int i);
int script_test_fixed(int i);

int compat_printf(const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vprintf(fmt, ap);
    va_end(ap);
    return n;
}

/* ---- site_handler's stand-in ---- */

/* arguments each command uses (roomcode.c) */
static const int arity[33] = {
    0, 2, 1, 2, 2, 2, 1, 0, 0, 1, 4, 1, 2, 1, 2, 3, 0, 1, 0, 0, 0, 0, 2, 4,
    1, 1, 1, 0, 2, 2, 3, 2, 1
};

#define LOG_MAX 64
struct call { int cmd, arg[4]; };
static struct call log[LOG_MAX];
static int n_log, overflow;
static unsigned effect_seed;
static int delays;

static unsigned next_rand(unsigned *s)
{
    *s = *s * 1103515245u + 12345u;
    return *s >> 16;
}

void site_handler(int cmd, unsigned a, int b, int c, int d)
{
    int args[4] = { (int)(a & 0xffff), b, c, d };
    int i, k;

    if (cmd < 0 || cmd > 32) {
        printf("site_handler: command %d\n", cmd);
        exit(2);
    }
    if (n_log == LOG_MAX) {
        overflow = 1;
        return;
    }
    k = arity[cmd];
    if (cmd == 30 && args[0] == 0)
        k = 1;
    log[n_log].cmd = cmd;
    for (i = 0; i < 4; i++)
        log[n_log].arg[i] = i < k ? args[i] : 0;
    n_log++;
    /* what the game might do meanwhile: a result, a few changed bytes */
    *(short *)(DS + LINK_STATE + 0xd4) = (short)(next_rand(&effect_seed) % 48 - 4);
    for (i = next_rand(&effect_seed) % 3; i > 0; i--)
        DS[LINK_STATE + next_rand(&effect_seed) % STATE_LEN] = (unsigned char)next_rand(&effect_seed);
}

void delay(int ticks)
{
    delays += ticks;
}

/* the interpreter's BIOS clock (int 1Ah), which no C version uses */
int bios_ticks(void)
{
    return 0;
}

void plat_wait_frame(void)
{
}

/* ---- the trials ---- */

static unsigned char *read_file(const char *path, long *len)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;

    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    *len = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc(*len ? *len : 1);
    if (fread(b, 1, *len, f) != (size_t)*len) {
        fclose(f);
        free(b);
        return 0;
    }
    fclose(f);
    return b;
}

static void randomise_state(unsigned *s)
{
    unsigned char *st = DS + LINK_STATE;
    int i;

    for (i = 0; i < STATE_LEN; i += 2) {
        unsigned r = next_rand(s);
        int v;

        switch (r % 10) {
        case 0: case 1: case 2: case 3: case 4:
            v = (int)(next_rand(s) % 80) - 8;           /* small */
            break;
        case 5:
            v = (int)(next_rand(s) % 2400) - 1200;
            break;
        case 6:
            v = 0;
            break;
        case 7:                                         /* bytes */
            v = (int)(next_rand(s) % 80 - 8) & 0xff;
            v |= ((int)(next_rand(s) % 80 - 8) & 0xff) << 8;
            break;
        default:
            v = (int)(next_rand(s) & 0xffff);
        }
        /* at an odd offset as often as an even one */
        if (r & 0x100 && i + 2 < STATE_LEN) {
            st[i + 1] = (unsigned char)v;
            st[i + 2] = (unsigned char)(v >> 8);
            st[i] = (unsigned char)next_rand(s);
            i++;
        } else {
            st[i] = (unsigned char)v;
            if (i + 1 < STATE_LEN)
                st[i + 1] = (unsigned char)(v >> 8);
        }
    }
    /* the word at +A3 (trade_held+2) indexes a price list in the block
       (R24): kept below 400h, short of the interpreter's own stack */
    st[0xa4] &= 3;
}

static unsigned char before[0x10000], after_cpu[0x10000];
static struct call log_cpu[LOG_MAX];

static int same_ds(const unsigned char *a, const unsigned char *b, int *where)
{
    int i;

    for (i = 0; i < 0x10000; i++) {
        if (i >= STACK_LOW && i < STACK_TOP)
            continue;
        if (a[i] != b[i]) {
            *where = i;
            return 0;
        }
    }
    return 1;
}

static int failures;

static void report(const char *res, u16 off, int trial, const char *what)
{
    if (failures++ < 20)
        printf("FAIL %s %04X trial %d: %s\n", res, off, trial, what);
}

/* Run entry i of the table on the block at blk (a copy of res). */
static int try_entry(const char *res, int i, unsigned char *blk, int trials, unsigned seed)
{
    void (*fn)(unsigned char *);
    u16 off = script_test_entry(i, blk, &fn);
    int t, where;
    char msg[160];

    if (!fn)
        return 0;
    if (script_test_native_only(i)) {
        delays = 0;
        fn(blk);
        if (delays != 60)
            report(res, off, 0, "tick wait is not delay(60)");
        return 1;
    }
    for (t = 0; t < trials; t++) {
        unsigned s = seed + t * 7919u, effects = s ^ 0x5bd1e995u;
        int fixed = script_test_fixed(i);

        randomise_state(&s);
        /* r26_00bc's bug writes through SI, which the interpreter starts
           at 0: [SI+4] is DS:0004, kept 0, so the stray word is DS:00CE */
        if (fixed)
            DS[4] = DS[5] = 0;
        memcpy(before, DS, 0x10000);

        n_log = overflow = 0;
        effect_seed = effects;
        cpu_run((u16)(blk - DS + off));
        memcpy(after_cpu, DS, 0x10000);
        if (fixed) {
            /* what the C version does instead: no stray word, say_tbl[0] */
            after_cpu[0xce] = before[0xce];
            after_cpu[0xcf] = before[0xcf];
            after_cpu[LINK_STATE + 0xce] = 0xff;
            after_cpu[LINK_STATE + 0xcf] = 0xff;
        }
        memcpy(log_cpu, log, sizeof log);
        int n_cpu = n_log;

        memcpy(DS, before, 0x10000);
        n_log = overflow = 0;
        effect_seed = effects;
        fn(blk);

        if (n_log != n_cpu || memcmp(log, log_cpu, n_log * sizeof log[0]) != 0) {
            int k;

            for (k = 0; k < n_log && k < n_cpu; k++)
                if (memcmp(&log[k], &log_cpu[k], sizeof log[0]))
                    break;
            snprintf(msg, sizeof msg, "calls differ at call %d (C %d calls, 8086 %d)"
                     ": C cmd %d %d %d, 8086 cmd %d %d %d", k, n_log, n_cpu,
                     k < n_log ? log[k].cmd : -1, k < n_log ? log[k].arg[0] : 0,
                     k < n_log ? log[k].arg[1] : 0,
                     k < n_cpu ? log_cpu[k].cmd : -1, k < n_cpu ? log_cpu[k].arg[0] : 0,
                     k < n_cpu ? log_cpu[k].arg[1] : 0);
            report(res, off, t, msg);
            return 1;
        }
        if (!same_ds(DS, after_cpu, &where)) {
            snprintf(msg, sizeof msg, "DS:%04X is %02X in C, %02X in the 8086 (was %02X)",
                     where, DS[where], after_cpu[where], before[where]);
            report(res, off, t, msg);
            return 1;
        }
        memcpy(DS, before, 0x10000);
    }
    return 1;
}

static int by_number(const void *a, const void *b)
{
    const char *x = *(const char **)a, *y = *(const char **)b;
    int c = strncmp(x, y, 1);

    if (c)
        return -c;          /* rooms (R) before sites (D) */
    return atoi(x + strcspn(x, "0123456789")) - atoi(y + strcspn(y, "0123456789"));
}

int main(int argc, char **argv)
{
    const char *image = argc > 1 ? argv[1] : "work/dos/neuro_image.bin";
    const char *resdir = argc > 2 ? argv[2] : "work/dos/res/dec";
    int trials = argc > 3 ? atoi(argv[3]) : 300;
    static unsigned char clean[IMAGE_MAX];
    char *names[512];
    int n_names = 0, n, i, j, tested = 0, routines = 0;
    int *hit;
    long len;
    unsigned char *img;
    DIR *d;
    struct dirent *e;

    if (!(img = read_file(image, &len)) || len > IMAGE_MAX) {
        printf("test_scripts: cannot read %s\n", image);
        return 2;
    }
    memcpy(dos_image, img, len);
    memcpy(clean, dos_image, sizeof clean);
    if (!(d = opendir(resdir))) {
        printf("test_scripts: cannot read %s\n", resdir);
        return 2;
    }
    while ((e = readdir(d)) != 0 && n_names < 512) {
        int k;
        const char *nm = e->d_name;

        if ((nm[0] == 'R' && sscanf(nm, "R%d.BIH", &k) == 1 && strchr(nm, '.')
             && strcmp(strchr(nm, '.'), ".BIH") == 0)
            || (strncmp(nm, "DB", 2) == 0 && sscanf(nm, "DB%d.BIH", &k) == 1))
            names[n_names++] = strdup(nm);
    }
    closedir(d);
    qsort(names, n_names, sizeof names[0], by_number);

    n = script_test_count();
    hit = calloc(n, sizeof *hit);
    for (j = 0; j < n_names; j++) {
        char path[1024];
        unsigned char *res, *blk;
        int site = names[j][0] == 'D';

        snprintf(path, sizeof path, "%s/%s", resdir, names[j]);
        if (!(res = read_file(path, &len)))
            continue;
        memcpy(dos_image, clean, sizeof clean);
        blk = DS + (site ? TEXT_LINES : ROOM_BUF);
        memcpy(blk, res, len);
        /* the header the game writes after loading (room_event 0,
           can_connect): link_state's offset and the trap address */
        if (site) {
            blk[0x10] = LINK_STATE & 0xff, blk[0x11] = LINK_STATE >> 8;
            blk[0x12] = 0, blk[0x13] = 0, blk[0x14] = TRAP_SEG & 0xff, blk[0x15] = TRAP_SEG >> 8;
        } else {
            blk[0] = 0, blk[1] = 0, blk[2] = TRAP_SEG & 0xff, blk[3] = TRAP_SEG >> 8;
            blk[4] = LINK_STATE & 0xff, blk[5] = LINK_STATE >> 8;
        }
        for (i = 0; i < n; i++) {
            unsigned seed = (unsigned)(j * 131 + i * 17 + 1);

            if (try_entry(names[j], i, blk, trials, seed)) {
                hit[i]++;
                tested++;
            }
        }
        free(res);
    }
    for (i = 0; i < n; i++)
        if (hit[i])
            routines++;
        else
            printf("FAIL table entry %d matches no block\n", i), failures++;
    printf("test_scripts: %d entries of %d in %d blocks, %d trials each: %s\n",
           routines, n, n_names, trials, failures ? "FAILED" : "all match");
    return failures != 0;
}
