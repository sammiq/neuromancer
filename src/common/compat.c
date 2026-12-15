/* cflags: /Zi */
#include "port.h"
/* Standard-C versions of the Microsoft C library functions the game uses
 * that other C libraries lack.  Empty on DOS, where MSC's own library
 * provides the originals; elsewhere port.h maps their names here.
 *
 *   stricmp, strcmpi  compare ignoring case (as MSC: both sides lowercased)
 *   strupr            make a string upper case in place */

#ifndef PLAT_DOS
#include <ctype.h>

int compat_stricmp(const char *a, const char *b)
{
    int ca, cb;

    do {
        ca = tolower((unsigned char)*a++);
        cb = tolower((unsigned char)*b++);
    } while (ca == cb && ca != 0);
    return ca - cb;
}

char *compat_strupr(char *s)
{
    char *p;

    for (p = s; *p != 0; p++)
        *p = (char)toupper((unsigned char)*p);
    return s;
}
#endif
