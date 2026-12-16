/* files.c: the game's file access.  The DOS game reads both data files,
 * and keeps its save games inside NEURO1.DAT; it opens them as DOS paths
 * ("A:neuro1.dat").  Here the drive is dropped and the name looked up, in
 * any case, in port_data_dir.  Handles are POSIX file descriptors, as
 * DOS's are small integers. */

#include <SDL3/SDL.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

#include "port.h"
#include "sdl3port.h"

const char *port_data_dir = ".";

/* port_data_dir/name, with the name's case as it is on disk */
static void data_path(char *out, size_t size, const char *name)
{
    DIR *d;
    struct dirent *e;

    SDL_snprintf(out, size, "%s/%s", port_data_dir, name);
    if ((d = opendir(port_data_dir)) == NULL)
        return;
    while ((e = readdir(d)) != NULL)
        if (strcasecmp(e->d_name, name) == 0) {
            SDL_snprintf(out, size, "%s/%s", port_data_dir, e->d_name);
            break;
        }
    closedir(d);
}

int plat_open(char *path, int mode, i16 *handle)
{
    char full[1024];
    const char *name;
    int fd;

    name = strrchr(path, ':');
    name = name ? name + 1 : path;
    data_path(full, sizeof full, name);
    fd = open(full, mode == 0 ? O_RDONLY : O_RDWR);
    if (fd < 0)
        return 2;                       /* DOS: file not found */
    *handle = (i16)fd;
    return 0;
}

void plat_close(int handle)
{
    close(handle);
}

int plat_drive(void)
{
    return 3;                           /* C: (the game counts A: as 1) */
}

/* The port's save games: one file per slot, in its own layout. */
int plat_save_open(int slot, int write, i16 *handle)
{
    char name[32], full[1024];
    int fd;

    SDL_snprintf(name, sizeof name, "neuro-save%d.sav", slot);
    data_path(full, sizeof full, name);
    fd = write ? open(full, O_WRONLY | O_CREAT | O_TRUNC, 0644)
               : open(full, O_RDONLY);
    if (fd < 0)
        return 1;
    *handle = (i16)fd;
    return 0;
}

/* lowlevel.asm's DOS calls */
int file_read(int handle, char *buf, int n)
{
    return (int)read(handle, buf, (unsigned)n);
}

int file_write(int handle, void *buf, unsigned n)
{
    return (int)write(handle, buf, n);
}

void file_skip(int handle, i32 distance)
{
    lseek(handle, distance, SEEK_CUR);
}

/* Stop with a message if the data files are not where we look. */
void port_files_check(void)
{
    static const char *need[] = { "neuro1.dat", "neuro2.dat" };
    char full[1024];
    struct stat st;
    int i;

    for (i = 0; i < 2; i++) {
        data_path(full, sizeof full, need[i]);
        if (stat(full, &st) != 0) {
            SDL_Log("%s not found in %s: give the folder with the game's "
                    "data files on the command line", need[i], port_data_dir);
            exit(1);
        }
    }
}
