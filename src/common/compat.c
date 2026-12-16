/* cflags: /Zi */
#include "port.h"
/* Standard-C versions of the Microsoft C library functions the game uses
 * that other C libraries lack.  Empty on DOS, where MSC's own library
 * provides the originals; elsewhere port.h maps their names here.
 *
 *   stricmp, strcmpi  compare ignoring case (as MSC: both sides lowercased)
 *   strnicmp          the same, at most n characters
 *   strupr            make a string upper case in place
 *   sprintf, printf   MSC's formats: %ld is 32 bits (i32 here), as are the
 *                     F and N (far, near) pointer size modifiers ignored
 *   rand, srand       MSC's generator, so the game's dice roll the same
 *   getch, kbhit      conio.h's keyboard, through the port's input */

#ifndef PLAT_DOS
#include <stdarg.h>
#include <ctype.h>

extern int key_waiting(void);

int compat_stricmp(const char *a, const char *b)
{
    int ca, cb;

    do {
        ca = tolower((unsigned char)*a++);
        cb = tolower((unsigned char)*b++);
    } while (ca == cb && ca != 0);
    return ca - cb;
}

int compat_strnicmp(const char *a, const char *b, int n)
{
    int ca, cb;

    if (n <= 0)
        return 0;
    do {
        ca = tolower((unsigned char)*a++);
        cb = tolower((unsigned char)*b++);
    } while (ca == cb && ca != 0 && --n != 0);
    return ca - cb;
}

char *compat_strupr(char *s)
{
    char *p;

    for (p = s; *p != 0; p++)
        *p = (char)toupper((unsigned char)*p);
    return s;
}
/* Rewrite a format for this C library: i32 is an int, so drop the l size
 * modifier, and drop MSC's F and N pointer modifiers. */
static void dos_format(char *out, const char *fmt, size_t size)
{
    char *end = out + size - 1;

    while (*fmt && out < end) {
        if (*fmt != '%') {
            *out++ = *fmt++;
            continue;
        }
        *out++ = *fmt++;
        if (*fmt == '%') {
            if (out < end)
                *out++ = *fmt++;
            continue;
        }
        while (*fmt && strchr("-+ #0123456789.*", *fmt) && out < end)
            *out++ = *fmt++;
        while (*fmt == 'l' || *fmt == 'F' || *fmt == 'N' || *fmt == 'h')
            fmt++;
        if (*fmt && out < end)
            *out++ = *fmt++;
    }
    *out = 0;
}

#undef sprintf
#undef printf
int compat_sprintf(char *buf, const char *fmt, ...)
{
    char f[256];
    va_list ap;
    int n;

    dos_format(f, fmt, sizeof f);
    va_start(ap, fmt);
    n = vsprintf(buf, f, ap);
    va_end(ap);
    return n;
}

int compat_printf(const char *fmt, ...)
{
    char f[256];
    va_list ap;
    int n;

    dos_format(f, fmt, sizeof f);
    va_start(ap, fmt);
    n = vprintf(f, ap);
    va_end(ap);
    return n;
}

static unsigned long holdrand = 1;

void compat_srand(unsigned seed)
{
    holdrand = seed;
}

int compat_rand(void)
{
    holdrand = (holdrand * 214013UL + 2531011UL) & 0xffffffffUL;
    return (int)((holdrand >> 16) & 0x7fff);
}

int compat_kbhit(void)
{
    return key_waiting() != 0;
}

int compat_getch(void)
{
    return plat_read_key() & 0xff;
}
#endif
