/* cflags: /Zi */
#include "port.h"
/* Tick-based delays: CS:3A30-3A9E.
 * The ends of this original source file are not known yet. */

extern long bios_ticks(void);

extern long delay_end;

void delay(int ticks)
{
    long end;

    end = bios_ticks() + ticks;
    while (bios_ticks() < end)
        ;
}

void start_delay(int ticks)
{
    delay_end = bios_ticks() + ticks;
}

int delay_done(void)
{
    return bios_ticks() >= delay_end;
}
