/* stubs.c: the DOS program's assembly routines and DOS-only C that have no
 * port yet.  Each reports itself the first time it is called and does
 * nothing.  Moved out of here as they are ported. */

#include <SDL3/SDL.h>
#include "port.h"
#include "sdl3port.h"

struct sprite;
struct item;

void port_stub(const char *name)
{
    static const char *seen[64];
    int i;

    for (i = 0; i < 64 && seen[i]; i++)
        if (seen[i] == name)
            return;
    if (i < 64)
        seen[i] = name;
    SDL_Log("stub: %s", name);
}

/* src/dos/setup.c: the hardware set-up screen */
void setup_screen(void) { STUB(); }

/* lowlevel.asm: DOS and BIOS */
void hook_int1b(void) { STUB(); }
void restore_int1b(void) { STUB(); }
void hook_int24(void) { STUB(); }
void unhook_int24(void) { STUB(); }
void set_video_mode(int mode) { (void)mode; STUB(); }

/* lowlevel.asm: text, mouse, scripts */
void draw_text(int x, int y, char *s, char *font, int n)
{
    (void)x; (void)y; (void)s; (void)font; (void)n;
    STUB();
}
void mouse_init(int kind) { (void)kind; STUB(); }
void poll_mouse(void) { STUB(); }

unsigned char *script_cmp(unsigned char *op)
{
    (void)op;
    SDL_Log("stub: script_cmp: room scripts are not ported yet");
    exit(1);
}

unsigned char *script_test(unsigned char *op)
{
    (void)op;
    SDL_Log("stub: script_test: room scripts are not ported yet");
    exit(1);
}

void plat_run_code(u16 off)
{
    SDL_Log("stub: plat_run_code(%04X): no 8086 interpreter yet", off);
}

/* layers.asm and blit.asm: sprites and drawing */
void layers_init(void) { STUB(); }
void place_sprite(int n, int x, int y, struct sprite *s, int mode)
{
    (void)n; (void)x; (void)y; (void)s; (void)mode;
    STUB();
}
void draw_sprite(int n, int dx, int dy, struct sprite *s)
{
    (void)n; (void)dx; (void)dy; (void)s;
    STUB();
}
void draw_cursor(int a, int b, int c, int d, int e)
{
    (void)a; (void)b; (void)c; (void)d; (void)e;
    STUB();
}
void flush_cursor(void) { STUB(); }
void free_layer(int n) { (void)n; STUB(); }
void show_layer(int n) { (void)n; STUB(); }
void show_rect(int a, int b, int c, int d, int e)
{
    (void)a; (void)b; (void)c; (void)d; (void)e;
    STUB();
}
void show_rect_pic(int a, int b, int c, int d)
{
    (void)a; (void)b; (void)c; (void)d;
    STUB();
}
void scroll_up(struct sprite *s, int a, int b, int c, int d, int e)
{
    (void)s; (void)a; (void)b; (void)c; (void)d; (void)e;
    STUB();
}

/* unpack.asm: the resource decompressor */
void unpack_init(void) { STUB(); }
int unpack_file(void *dst, i32 max)
{
    (void)dst; (void)max;
    STUB();
    return 0;
}

/* sound.asm */
void sound_init(void) { STUB(); }
void sound_play(int n) { (void)n; STUB(); }
void sound_stop(void) { STUB(); }

/* items.asm: using items (game logic, in assembly on DOS) */
int use_item(struct item *it) { (void)it; STUB(); return 0; }
void inv_use(void) { STUB(); }
void erase_soft(void) { STUB(); }
