/* cflags: /Os */
#include "port.h"
/* Resource directory lookup (NEURO.EXE _TEXT:3043). */
#include <string.h>

DOS_LAYOUT_BEGIN
struct resource {
    char name[14];
    i32 offset;
    i32 size;
};
DOS_LAYOUT_END

extern struct resource res_neuro1[];    /* NEURO1.DAT directory */
extern struct resource res_neuro2[];    /* NEURO2.DAT directory */
extern struct resource *cur_res;

/* Returns 1 or 2 (which DAT file holds name) and leaves cur_res pointing
 * at its entry, or returns 0 with cur_res = 0. */
int find_resource(char *name)
{
    int n;

    for (n = 87, cur_res = res_neuro1; n--; cur_res++)
        if (!stricmp(cur_res->name, name))
            return 1;
    for (n = 151, cur_res = res_neuro2; n--; cur_res++)
        if (!stricmp(cur_res->name, name))
            return 2;
    cur_res = 0;
    return 0;
}
