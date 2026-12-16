/* cflags: /Zi */
#include "port.h"
/* Text message windows: CS:338E-34AE.
 * One original source file: nop pads mark both ends.
 * Names are provisional, chosen from how the values are used. */

#include <string.h>

#define LINE_LEN 38

extern unsigned char mouse_buttons;
extern i16 last_key;
extern char text_lines[][LINE_LEN + 1];

extern int poll_input(void);
extern void update_mouse(void);
extern void wait_release(void);
extern void close_window(void);
extern void start_delay(int);
extern int delay_done(void);
extern void pad_line(char *, int);
extern void open_window(int, int);
extern void draw_lines();
extern void FAR wrap_start(char *, char *, int);
extern int FAR wrap_next(void);

#ifndef PLAT_DOS
extern void wait_buttons_up(void);
#endif
void text_window(char *text, int style);

int message_key(char *text)
{
    text_window(text, 1);
    while (poll_input())
        ;
    last_key = 0;
#ifndef PLAT_DOS
    wait_buttons_up();
#endif
    update_mouse();
    while (!(mouse_buttons & 3) && !poll_input())
        update_mouse();
    close_window();
    if (mouse_buttons & 1) {
        start_delay(2);
        while (!delay_done())
            ;
        return ' ';
    } else if (mouse_buttons & 2)
        return '\r';
    else
        return (unsigned char)last_key;
}

void message_window(char *text)
{
    text_window(text, 5);
}

void message_wait(char *text)
{
    text_window(text, 8);
    wait_release();
    close_window();
}

void text_window(char *text, int style)
{
    char line[40];
    char *dst;
    int n;

    wrap_start(text, line, LINE_LEN);
    n = 0;
    dst = text_lines[0];
    while (wrap_next()) {
        pad_line(line, LINE_LEN);
        strcpy(dst, line);
        dst += LINE_LEN + 1;
        n++;
    }
    open_window(style, n);
    draw_lines(text_lines, 0, 0, 0);
}

void show_lines(char *lines)
{
    draw_lines(lines);
}
