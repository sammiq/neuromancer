/* cflags: /Zi */
#include "port.h"
/* sound.c: the PC speaker music driver, in C for ports (on DOS it is
 * assembly, src/dos/sound.asm, which this follows step for step).
 *
 * It runs on the driver's own data segment in the DOS image (SEG_16F2,
 * from snd_tick at offset 0): the songs, waves and envelopes there point
 * at each other with 16-bit offsets into it, so they are used as they are.
 * Four voices of 30h bytes each (from snd_voice), of which the first one
 * sounding plays.  Word 0 of a voice counts down the current note, word 2
 * points into its sequence; the rest hold pitch, slides, vibrato and the
 * envelope list.
 *
 * On DOS the driver takes over the timer interrupt; a port calls
 * sound_tick SOUND_TICK_HZ times a second (platform.h) and plays what it
 * says the speaker does. */

#ifndef PLAT_DOS

extern unsigned char snd_tick[];        /* the start of the segment */

/* offsets in the segment (see src/dos/sound.asm) */
#define SND_SONG     0x0004
#define SND_CUR      0x0006
#define SND_VOICES   0x0008
#define SND_NOTES    0x000a
#define SND_RET      0x000c
#define SND_LENGTHS  0x000e
#define SND_VOICE    0x002d
#define SND_FREQS    0x01ad
#define SND_SONGS    0x01d0
#define VOICE_SIZE   0x30

static u16 speaker_div;         /* timer 2's divisor, as the speaker has it */

static unsigned b8(u16 off) { return snd_tick[off]; }

static u16 w16(u16 off)
{
    return (u16)(snd_tick[off] | snd_tick[(u16)(off + 1)] << 8);
}

static void set16(u16 off, unsigned v)
{
    snd_tick[off] = (unsigned char)v;
    snd_tick[(u16)(off + 1)] = (unsigned char)(v >> 8);
}

/* Run voice si's sequence up to its next note.  Bytes FA-FF are
 * opcodes; others are notes of two bytes: the top 3 bits of the first
 * pick the voice, the low 5 a length; the low 7 bits of the second are the
 * pitch (7Fh a rest), its bit 7: another note follows at the same time. */
static void seq_run(u16 si)
{
    u16 di = w16(si + 2), v, ax, n;
    unsigned op, cl, len;

    if (di == 0)
        return;
    set16(SND_CUR, si);
    op = b8(di++);
    for (;;) {
        if (op >= 0xfa) {
            switch (op) {
            case 0xfe:              /* FE n target: loop until word n runs out */
                n = (u16)b8(di++);
                ax = w16(di);
                di += 2;
                if (w16(si + n) != 0) {
                    set16(si + n, w16(si + n) - 1);
                    if (w16(si + n) == 0)
                        break;
                }
                di = ax;
                break;
            case 0xfd:              /* FD v: make voice v current and reset it */
                si = (u16)(w16(di) + w16(SND_VOICES));
                di += 2;
                /* fall through */
            case 0xfa:              /* FA: reset the current voice */
                for (n = 4; n <= 0x24; n += 2)
                    if (n != 0x0e && n != 0x14)
                        set16(si + n, 0);
                break;
            case 0xff:              /* FF n w: set word n to w; n = 0 ends */
                n = (u16)b8(di++);
                set16(si + n, w16(di));
                di += 2;
                if (n == 0)
                    goto wait;
                break;
            case 0xfb:              /* FB: return from a called sequence */
                di = w16(SND_RET);
                break;
            default:                /* FC addr: call the sequence at addr */
                ax = w16(di);
                di += 2;
                set16(SND_RET, di);
                di = ax;
                break;
            }
            op = b8(di++);
            continue;
        }
        /* a note: di is at its pitch byte */
        v = (u16)((op >> 5) * VOICE_SIZE + w16(SND_VOICES));
        len = w16(si + 0x0e) & 0xff;
        if (len == 0)
            len = 1;
        set16(si, (len * b8(SND_LENGTHS + (op & 0x1f))) & 0xffff);
        ax = (u16)(b8(di) & 0x7f);
        if (ax != 0x7f) {
            u16 cx = w16(si);

            set16(v, cx);
            set16(v + 0x14, cx - w16(v + 0x10));
            ax = (u16)(ax + w16(v + 0x12));
            set16(v + 0x18, 0);
            set16(v + 0x1a, 1);
            cl = 0xff;              /* the octave: cl wraps as a byte */
            do {
                cl = (cl + 1) & 0xff;
                n = ax;
                ax = (u16)(ax - 12);
            } while (n >= 12);
            ax = (u16)(ax + 12);
            ax = w16(w16(SND_NOTES) + ax * 2);
            ax = cl >= 16 ? 0 : (u16)(ax >> cl);     /* 8086: count not masked */
            set16(v + 4, ax);
            set16(v + 8, ax);
        }
        if (!(b8(di++) & 0x80))     /* the pitch byte's bit 7 */
            break;
        op = b8(di++);              /* another note at the same time */
    }
wait:
    si = w16(SND_CUR);
    if (w16(si) == 0)
        di = 0;
    set16(si + 2, di);
}

/* Step voice si: pitch slides, vibrato from a wave table, the envelope
 * list, and the sequence when its note runs out. */
static void voice_step(u16 si)
{
    u16 ax, bx;
    u16 dx = 0;
    int guard;

    set16(si + 0x0a, w16(si + 0x0a) + w16(si + 0x0c));
    set16(si + 0x04, w16(si + 0x04) + w16(si + 0x06));
    ax = (u16)(w16(si + 0x1e) + w16(si + 0x20));
    if (ax != 0) {
        if (ax >= w16(si + 0x24))
            ax = (u16)(ax - w16(si + 0x24));
        set16(si + 0x1e, ax);
        ax = (u16)(((i16)ax >> 4) + w16(si + 0x1c));
        ax = (u16)(b8(ax) << 8);
        dx = (u16)(((i32)(i16)ax * (i16)w16(si + 0x22)) >> 16);
    }
    set16(si + 8, dx + w16(si + 4));
    if (w16(si + 0x14) != 0) {
        set16(si + 0x14, w16(si + 0x14) - 1);
        if (w16(si + 0x14) == 0) {
            set16(si + 0x18, 0x10);
            set16(si + 0x1a, 1);
        }
    }
    set16(si, w16(si) - 1);
    if (w16(si) == 0)
        seq_run(si);
    if (w16(si + 0x1a) == 0)
        return;
    set16(si + 0x1a, w16(si + 0x1a) - 1);
    if (w16(si + 0x1a) != 0)
        return;
    for (guard = 0; guard < 0x4000; guard++) {     /* the envelope list */
        bx = (u16)(w16(si + 0x16) + w16(si + 0x18));
        if (w16(bx + 2) != 0xffff) {
            set16(si + 0x0c, w16(bx));
            set16(si + 0x1a, w16(bx + 2));
            set16(si + 0x18, w16(si + 0x18) + 4);
            return;
        }
        ax = w16(bx);
        set16(si + 0x0a, ax);
        if (ax == 0)
            set16(si + 0x0c, 0);
        set16(si + 0x18, w16(si + 0x18) + 4);
    }
}

/* One tick of the driver (SOUND_TICK_HZ a second): step the four voices;
 * the first one sounding drives the speaker.  Returns the speaker's gate
 * bits (port 61h bits 0-1: it sounds when both are set) and sets *div to
 * timer 2's divisor (the tone is 1193182 / div Hz, 0 meaning 65536). */
int sound_tick(unsigned *div)
{
    u16 si, speaker = 0;
    int gate = 0, i;

    /* (on DOS a tick that comes while sound_play sets up the voices is
     * skipped; here sound_play holds the platform's sound lock) */
    if (w16(SND_SONG) != 0) {
        set16(SND_NOTES, SND_FREQS);
        set16(SND_VOICES, SND_VOICE);
        for (i = 0, si = SND_VOICE; i < 4; i++, si += VOICE_SIZE) {
            if (w16(si) == 0)
                continue;
            voice_step(si);
            if (!speaker && w16(si + 0x0a) != 0 && w16(si) != 0)
                speaker = si;
        }
        if (speaker) {
            speaker_div = w16(speaker + 8);
            gate = w16(speaker + 0x0a) & 3;
        }
    }
    *div = speaker_div;
    return gate;
}

/* sound_play(song): start song (0: silence) on its voices. */
void sound_play(int song)
{
    u16 si = (u16)(song * 8), di = SND_VOICE, ax;
    int i, n;

    plat_sound_lock();
    set16(SND_SONG, (unsigned)song);
    for (i = 0; i < 4; i++, di += VOICE_SIZE, si += 2) {
        ax = w16(SND_SONGS + si);
        if (ax == 0)
            continue;
        for (n = 0; n < VOICE_SIZE; n += 2)
            set16(di + n, 0);
        set16(di + 2, ax);
        set16(di, 1);
    }
    plat_sound_unlock();
}

void sound_init(void)
{
    plat_sound_open();
}

void sound_stop(void)
{
    plat_sound_close();
}

#endif
