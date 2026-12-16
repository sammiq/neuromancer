/* audio.c: the PC speaker, for the music driver in src/common/sound.c.
 *
 * An SDL audio stream asks for samples; for each, the driver is stepped
 * at its own rate (SOUND_TICK_HZ) and the speaker's square wave is drawn,
 * averaged over 8 points a sample to soften its aliasing.
 *
 * For testing: NEURO_WAV=file.wav also records what is played (mono,
 * 16-bit, at the stream's rate).  SDL_AUDIO_DRIVER=dummy needs no sound
 * device. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include "port.h"
#include "sdl3port.h"

#define RATE        48000
#define OVERSAMPLE  8
#define LEVEL       0.12f       /* the speaker's loudness, of full scale */
#define PIT_HZ      1193182.0

static SDL_AudioStream *stream;
static double tick_pos;         /* time to the next driver tick, in samples */
static double phase;            /* of the square wave, 0-1 */
static double step;             /* phase advance a sub-sample */
static int gate;
static FILE *wav;
static Uint32 wav_bytes;

static void wav_header(void)
{
    Uint8 h[44];
    Uint32 v;
    int i;

    SDL_memcpy(h, "RIFF\0\0\0\0WAVEfmt ", 16);
    v = 36 + wav_bytes;
    for (i = 0; i < 4; i++) h[4 + i] = (Uint8)(v >> 8 * i);
    v = 16;
    for (i = 0; i < 4; i++) h[16 + i] = (Uint8)(v >> 8 * i);
    h[20] = 1; h[21] = 0;                       /* PCM */
    h[22] = 1; h[23] = 0;                       /* mono */
    v = RATE;
    for (i = 0; i < 4; i++) h[24 + i] = (Uint8)(v >> 8 * i);
    v = RATE * 2;
    for (i = 0; i < 4; i++) h[28 + i] = (Uint8)(v >> 8 * i);
    h[32] = 2; h[33] = 0;
    h[34] = 16; h[35] = 0;
    SDL_memcpy(h + 36, "data", 4);
    v = wav_bytes;
    for (i = 0; i < 4; i++) h[40 + i] = (Uint8)(v >> 8 * i);
    fseek(wav, 0, SEEK_SET);
    fwrite(h, 1, sizeof h, wav);
    fseek(wav, 0, SEEK_END);
    fflush(wav);
}

/* The next driver tick: what the speaker does from now on. */
static void driver_tick(void)
{
    unsigned div;

    gate = sound_tick(&div);
    if (div == 0)
        div = 0x10000;
    step = PIT_HZ / div / (RATE * OVERSAMPLE);
}

static void SDLCALL fill(void *userdata, SDL_AudioStream *s, int additional, int total)
{
    float buf[512];
    Sint16 pcm[512];
    int n, i, k;

    (void)userdata;
    (void)total;
    additional /= (int)sizeof(float);
    while (additional > 0) {
        n = additional < 512 ? additional : 512;
        for (i = 0; i < n; i++) {
            float sum = 0;

            if ((tick_pos -= 1) <= 0) {
                tick_pos += RATE / SOUND_TICK_HZ;
                driver_tick();
            }
            if (gate == 3)
                for (k = 0; k < OVERSAMPLE; k++) {
                    phase += step;
                    phase -= (int)phase;
                    sum += phase < 0.5 ? LEVEL : -LEVEL;
                }
            buf[i] = sum / OVERSAMPLE;
            pcm[i] = (Sint16)(buf[i] * 32767);
        }
        SDL_PutAudioStreamData(s, buf, n * (int)sizeof(float));
        if (wav) {
            fwrite(pcm, sizeof pcm[0], (size_t)n, wav);
            wav_bytes += (Uint32)n * 2;
        }
        additional -= n;
    }
    if (wav)
        wav_header();
}

/* main.c, through sound_init */
void plat_sound_open(void)
{
    SDL_AudioSpec spec = { SDL_AUDIO_F32, 1, RATE };
    const char *path = SDL_getenv("NEURO_WAV");

    if (stream)
        return;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("no sound: %s", SDL_GetError());
        return;
    }
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, fill, NULL);
    if (!stream) {
        SDL_Log("no sound: %s", SDL_GetError());
        return;
    }
    if (path && !(wav = fopen(path, "wb")))
        SDL_Log("NEURO_WAV: cannot write %s", path);
    if (wav)
        wav_header();
    SDL_ResumeAudioStreamDevice(stream);
}

/* resload.c, through sound_stop, as the game ends */
void plat_sound_close(void)
{
    if (!stream)
        return;
    SDL_DestroyAudioStream(stream);
    stream = NULL;
    if (wav) {
        wav_header();
        fclose(wav);
        wav = NULL;
    }
}

void plat_sound_lock(void)
{
    if (stream)
        SDL_LockAudioStream(stream);
}

void plat_sound_unlock(void)
{
    if (stream)
        SDL_UnlockAudioStream(stream);
}
