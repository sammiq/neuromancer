/* video.c: the window, the screen, events and the clock.
 *
 * The game composes its 320x200 screen itself (src/common/layers.c) in
 * colours 0-15 and hands over each area it changes (plat_show).  The DOS
 * game's VGA driver showed those as they are in mode 13h, whose palette
 * starts with the 16 standard CGA/EGA colours: so does this. */

#include <SDL3/SDL.h>
#include "port.h"
#include "sdl3port.h"

#define SCREEN_W 320
#define SCREEN_H 200
#define SCALE    3

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static Uint32 pixels[SCREEN_H][SCREEN_W];
static int changed;

/* The 16 standard colours, as the VGA's default palette has them. */
static const Uint8 palette_rgb[16][3] = {
    { 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0xaa }, { 0x00, 0xaa, 0x00 }, { 0x00, 0xaa, 0xaa },
    { 0xaa, 0x00, 0x00 }, { 0xaa, 0x00, 0xaa }, { 0xaa, 0x55, 0x00 }, { 0xaa, 0xaa, 0xaa },
    { 0x55, 0x55, 0x55 }, { 0x55, 0x55, 0xff }, { 0x55, 0xff, 0x55 }, { 0x55, 0xff, 0xff },
    { 0xff, 0x55, 0x55 }, { 0xff, 0x55, 0xff }, { 0xff, 0xff, 0x55 }, { 0xff, 0xff, 0xff },
};
static Uint32 palette[16];

void port_video_init(void)
{
    const SDL_PixelFormatDetails *fmt;
    int i;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        exit(1);
    }
    if (!SDL_CreateWindowAndRenderer("Neuromancer", SCREEN_W * SCALE, SCREEN_H * SCALE,
                                     SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("SDL_CreateWindowAndRenderer: %s", SDL_GetError());
        exit(1);
    }
    {   /* for testing letterboxing: NEURO_WINDOW=WxH */
        const char *size = SDL_getenv("NEURO_WINDOW");
        int w, h;

        if (size && SDL_sscanf(size, "%dx%d", &w, &h) == 2)
            SDL_SetWindowSize(window, w, h);
    }
    SDL_SetRenderLogicalPresentation(renderer, SCREEN_W, SCREEN_H,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888,
                                SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
    if (!texture) {
        SDL_Log("SDL_CreateTexture: %s", SDL_GetError());
        exit(1);
    }
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    fmt = SDL_GetPixelFormatDetails(SDL_PIXELFORMAT_XRGB8888);
    for (i = 0; i < 16; i++)
        palette[i] = SDL_MapRGB(fmt, NULL, palette_rgb[i][0], palette_rgb[i][1],
                                palette_rgb[i][2]);
    changed = 1;
}

/* A position in the window to one on the game's 320x200 screen. */
void port_window_to_screen(float wx, float wy, int *x, int *y)
{
    float sx = 0, sy = 0;

    SDL_RenderCoordinatesFromWindow(renderer, wx, wy, &sx, &sy);
    *x = (int)SDL_floorf(sx);
    *y = (int)SDL_floorf(sy);
}

/* main.c: the DOS game loads its video driver here; layers.c does its job. */
void plat_gfx_init(int video_mode)
{
    (void)video_mode;
}

void plat_show(int x, int y, int w, int h, const unsigned char *pix, int stride)
{
    int i, j;

    if (x < 0 || y < 0 || x + w > SCREEN_W || y + h > SCREEN_H)
        return;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            pixels[y + j][x + i] = palette[pix[j * stride + i] & 15];
    changed = 1;
}

static void present(void)
{
    SDL_UpdateTexture(texture, NULL, pixels, sizeof pixels[0]);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
    changed = 0;
}

/* The font: SDL's own 8x8 debug font, drawn once into a surface and read
 * back as bits (the DOS game uses the one in the PC's BIOS). */
const unsigned char *plat_font8x8(void)
{
    static unsigned char font[256 * 8];
    static int made;
    SDL_Surface *surf;
    SDL_Renderer *r;
    char s[5];
    int c, row, col;

    if (made)
        return font;
    made = 1;
    surf = SDL_CreateSurface(8 * 256, 8, SDL_PIXELFORMAT_XRGB8888);
    r = surf ? SDL_CreateSoftwareRenderer(surf) : NULL;
    if (!r) {
        SDL_Log("font: %s", SDL_GetError());
        return font;
    }
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    for (c = 32; c < 256; c++) {
        if (c >= 127 && c < 160)
            continue;
        /* the character as UTF-8: Latin-1 above 127 */
        if (c < 128) {
            s[0] = (char)c;
            s[1] = 0;
        } else {
            s[0] = (char)(0xc0 | c >> 6);
            s[1] = (char)(0x80 | (c & 0x3f));
            s[2] = 0;
        }
        SDL_RenderDebugText(r, (float)(c * 8), 0, s);
    }
    SDL_FlushRenderer(r);
    for (c = 0; c < 256; c++)
        for (row = 0; row < 8; row++) {
            const Uint32 *p = (const Uint32 *)((const Uint8 *)surf->pixels + row * surf->pitch)
                              + c * 8;
            unsigned char bits = 0;

            for (col = 0; col < 8; col++)
                if (p[col] & 0x00ffffff)
                    bits |= 0x80 >> col;
            font[c * 8 + row] = bits;
        }
    SDL_DestroyRenderer(r);
    SDL_DestroySurface(surf);
    return font;
}

static void save_screen(const char *path)
{
    SDL_Surface *surf;

    surf = SDL_CreateSurfaceFrom(SCREEN_W, SCREEN_H, SDL_PIXELFORMAT_XRGB8888,
                                 pixels, sizeof pixels[0]);
    if (!surf || !SDL_SaveBMP(surf, path))
        SDL_Log("save %s: %s", path, SDL_GetError());
    SDL_DestroySurface(surf);
}

/* For testing: with NEURO_SHOT=file.bmp set, save the screen there after
 * NEURO_SHOT_MS milliseconds (default 3000) and quit. */
static void screenshot_check(Uint64 now)
{
    const char *path = SDL_getenv("NEURO_SHOT");
    const char *ms = SDL_getenv("NEURO_SHOT_MS");

    if (!path || now < (Uint64)(ms ? SDL_atoi(ms) : 3000))
        return;
    save_screen(path);
    SDL_Quit();
    exit(0);
}

/* For testing: NEURO_EVENTS, a list of "MS:ACTION" separated by ";", run
 * MS milliseconds after start, as events from SDL would be:
 *   move:X,Y      the pointer to X,Y in the window
 *   at:X,Y        the pointer to X,Y on the game's screen (through the
 *                 window: converted there and back)
 *   down:B, up:B  press, let go of button B (left, right, middle)
 *   click:B       both
 *   key:NAME      press and let go of a key, by SDL's name ("N", "Return")
 *   shift:NAME    the same with left Shift held
 *   shot:FILE     save the screen as a BMP
 *   log           print the game's mouse_x, mouse_y and mouse_buttons
 *   quit */
static void push_mouse(Uint32 type, float x, float y, int button)
{
    SDL_Event e;

    SDL_zero(e);
    e.type = type;
    e.common.timestamp = SDL_GetTicksNS();
    if (type == SDL_EVENT_MOUSE_MOTION) {
        e.motion.windowID = SDL_GetWindowID(window);
        e.motion.x = x;
        e.motion.y = y;
    } else {
        e.button.windowID = SDL_GetWindowID(window);
        e.button.button = (Uint8)button;
        e.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.clicks = 1;
        e.button.x = x;
        e.button.y = y;
    }
    SDL_PushEvent(&e);
}

static void push_key(const char *name, SDL_Keymod mod)
{
    SDL_Event e;
    SDL_Scancode sc = SDL_GetScancodeFromName(name);

    if (sc == SDL_SCANCODE_UNKNOWN) {
        SDL_Log("NEURO_EVENTS: no key %s", name);
        return;
    }
    SDL_zero(e);
    e.type = SDL_EVENT_KEY_DOWN;
    e.common.timestamp = SDL_GetTicksNS();
    e.key.windowID = SDL_GetWindowID(window);
    e.key.scancode = sc;
    e.key.key = SDL_GetKeyFromScancode(sc, mod, false);
    e.key.mod = mod;
    e.key.down = true;
    SDL_PushEvent(&e);
    e.type = SDL_EVENT_KEY_UP;
    e.key.down = false;
    SDL_PushEvent(&e);
}

static void script_step(Uint64 now)
{
    static const char *next;
    static float px, py;
    char action[256], *arg;
    const char *end;
    int ms, button;
    float x, y;
    size_t n;
    extern unsigned char mouse_buttons;
    extern i16 mouse_x, mouse_y;

    if (!next && !(next = SDL_getenv("NEURO_EVENTS")))
        return;
    while (*next) {
        if (SDL_sscanf(next, "%d:", &ms) != 1 || (Uint64)ms > now)
            return;
        end = SDL_strchr(next, ';');
        n = end ? (size_t)(end - next) : SDL_strlen(next);
        if (n >= sizeof action)
            n = sizeof action - 1;
        SDL_memcpy(action, next, n);
        action[n] = 0;
        next += n + (end ? 1 : 0);
        arg = SDL_strchr(action, ':') + 1;
        {
            char *colon = SDL_strchr(arg, ':');
            char *what = arg;

            arg = colon ? colon + 1 : "";
            if (colon)
                *colon = 0;
            button = !SDL_strcmp(arg, "right") ? SDL_BUTTON_RIGHT
                   : !SDL_strcmp(arg, "middle") ? SDL_BUTTON_MIDDLE : SDL_BUTTON_LEFT;
            if (!SDL_strcmp(what, "move") && SDL_sscanf(arg, "%f,%f", &x, &y) == 2) {
                px = x;
                py = y;
                push_mouse(SDL_EVENT_MOUSE_MOTION, px, py, 0);
            } else if (!SDL_strcmp(what, "at") && SDL_sscanf(arg, "%f,%f", &x, &y) == 2) {
                SDL_RenderCoordinatesToWindow(renderer, x + 0.5f, y + 0.5f, &px, &py);
                push_mouse(SDL_EVENT_MOUSE_MOTION, px, py, 0);
            } else if (!SDL_strcmp(what, "down"))
                push_mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, px, py, button);
            else if (!SDL_strcmp(what, "up"))
                push_mouse(SDL_EVENT_MOUSE_BUTTON_UP, px, py, button);
            else if (!SDL_strcmp(what, "click")) {
                push_mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, px, py, button);
                push_mouse(SDL_EVENT_MOUSE_BUTTON_UP, px, py, button);
            } else if (!SDL_strcmp(what, "key"))
                push_key(arg, SDL_KMOD_NONE);
            else if (!SDL_strcmp(what, "shift"))
                push_key(arg, SDL_KMOD_LSHIFT);
            else if (!SDL_strcmp(what, "shot"))
                save_screen(arg);
            else if (!SDL_strcmp(what, "log"))
                SDL_Log("t=%d window %.1f,%.1f: mouse_x %d mouse_y %d buttons %d",
                        ms, px, py, mouse_x, mouse_y, mouse_buttons);
            else if (!SDL_strcmp(what, "quit")) {
                SDL_Quit();
                exit(0);
            } else
                SDL_Log("NEURO_EVENTS: what is %s?", what);
        }
    }
}

/* Handle window events and show the screen if it changed; called whenever
 * the game polls the keyboard. */
void plat_wait_frame(void)
{
    static Uint64 next;
    Uint64 now = SDL_GetTicksNS();
    const Uint64 frame = SDL_NS_PER_SECOND / 70;

    if (next < now || next > now + frame)
        next = now + frame;
    while ((now = SDL_GetTicksNS()) < next) {
        port_pump_events();
        SDL_DelayNS(SDL_min(next - now, SDL_NS_PER_MS));
    }
    next += frame;
}

void port_pump_events(void)
{
    static Uint64 last_present;
    SDL_Event e;
    Uint64 now;

    now = SDL_GetTicks();
    script_step(now);
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) {
            SDL_Quit();
            exit(0);
        }
        port_input_event(&e);
    }
    screenshot_check(now);
    if (changed && now - last_present >= 16) {
        present();
        last_present = now;
    }
}

/* lowlevel.asm: the BIOS clock, 18.2 ticks a second */
i32 bios_ticks(void)
{
    return (i32)(SDL_GetTicks() * 1193182 / 65536 / 1000);
}
