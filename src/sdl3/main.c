/* main.c: the SDL3 port's entry point.
 *
 *   neuromancer [DATA-DIR]
 *
 * DATA-DIR holds the game's NEURO1.DAT and NEURO2.DAT (default: the
 * current directory).  Sets up, then runs the game's own main(), which
 * port.h names game_main. */

#include <SDL3/SDL.h>
#include "port.h"
#include "sdl3port.h"

#undef main
extern int game_main(int argc, char **argv);

int main(int argc, char **argv)
{
    static char *game_argv[] = { "NEURO.EXE", NULL };

    if (argc > 1)
        port_data_dir = argv[1];
    port_files_check();
    port_data_init();
    port_video_init();
    /* the DOS game takes any argument to mean: show the set-up screen */
    return game_main(1, game_argv);
}
