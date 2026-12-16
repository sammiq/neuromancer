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

/* lowlevel.asm: scripts */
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

/* sound.asm */
void sound_init(void) { STUB(); }
void sound_play(int n) { (void)n; STUB(); }
void sound_stop(void) { STUB(); }

/* items.asm: using items (game logic, in assembly on DOS) */
int use_item(struct item *it) { (void)it; STUB(); return 0; }
void inv_use(void) { STUB(); }
void erase_soft(void) { STUB(); }
