/* video.c: the window, events and the clock.  For now the window only
 * shows black: drawing comes with the port of layers.asm and blit.asm. */

#include <SDL3/SDL.h>
#include "port.h"
#include "sdl3port.h"

#define SCREEN_W 320
#define SCREEN_H 200
#define SCALE    3

static SDL_Window *window;
static SDL_Renderer *renderer;

void port_video_init(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        exit(1);
    }
    if (!SDL_CreateWindowAndRenderer("Neuromancer", SCREEN_W * SCALE, SCREEN_H * SCALE,
                                     SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("SDL_CreateWindowAndRenderer: %s", SDL_GetError());
        exit(1);
    }
    SDL_SetRenderLogicalPresentation(renderer, SCREEN_W, SCREEN_H,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

/* main.c: the DOS game loads a video driver for video_mode here. */
void plat_gfx_init(int video_mode)
{
    SDL_Log("plat_gfx_init: video mode %d", video_mode);
}

/* Handle window events; called whenever the game polls the keyboard. */
void port_pump_events(void)
{
    static Uint64 last_present;
    SDL_Event e;
    Uint64 now;

    while (SDL_PollEvent(&e))
        if (e.type == SDL_EVENT_QUIT) {
            SDL_Quit();
            exit(0);
        }
    now = SDL_GetTicks();
    if (now - last_present >= 16) {
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
        last_present = now;
    }
    SDL_Delay(1);       /* the game polls in tight loops */
}

/* lowlevel.asm: the BIOS clock, 18.2 ticks a second */
i32 bios_ticks(void)
{
    return (i32)(SDL_GetTicks() * 1193182 / 65536 / 1000);
}

/* lowlevel.asm and input.c: the keyboard (not ported yet) */
int key_waiting(void)
{
    port_pump_events();
    return 0;
}

unsigned plat_read_key(void)
{
    return 0;
}

unsigned plat_shift_state(void)
{
    return 0;
}
