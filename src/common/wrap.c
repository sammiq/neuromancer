/* cflags: /AM /Zi */
#include "port.h"
/* Word wrapping of game text into lines: SEG_0FD0 (far code; medium model,
 * default optimisation).  Bytes 1 and 2 in the text stand for the player's name
 * and the date.  Names are provisional. */

extern char *wrap_src, *wrap_dst;
extern i16 wrap_width, wrap_line;
extern i16 text_mode, text_col, text_row;
extern char alt_text[];
extern char clock_day;
extern char *FAR date_string(int);

int FAR code_len(char c);
char *FAR code_text(char c);
int FAR wstrlen(char *s);
void FAR wcopy(char *d, char *s, int n);
void FAR wstrcpy(char *d, char *s);

/* Start wrapping src into lines of width characters at dst. */
void FAR wrap_start(char *src, char *dst, int width)
{
    wrap_src = src;
    wrap_dst = dst;
    wrap_width = width;
    wrap_line = -1;
    text_mode = 0;
}

/* Put the next line at wrap_dst; 0 at the end of the text.  An '@' in a
   line becomes '-' and its place is noted in text_col, text_row. */
int FAR wrap_next(void)
{
    char ch;
    char *line, *text, *look;
    int cnt, pos;

    text = wrap_src;
    if (*text == 0)
        return 0;
    line = wrap_dst;
    wrap_line++;
    pos = 0;
    while ((ch = *text) != '\r' && ch != 0 && pos < wrap_width) {
        for (; pos <= wrap_width && (ch = *text) != 0 && ch == ' '; pos++)
            *line++ = *text++;
        if (*text == '\r')
            break;
        if ((ch = *text) <= 5 && ch != 0) {
            if ((cnt = code_len(ch)) + pos <= wrap_width) {
                wstrcpy(line, code_text(*text));
                line += cnt;
                pos += cnt;
                text++;
            } else
                break;
        }
        look = text;
        for (cnt = 0; (ch = *look) != '\r' && ch != ' ' && ch != 0; cnt++)
            look++;
        if (pos + cnt <= wrap_width) {
            wcopy(line, text, cnt);
            if (*line == '@') {
                text_col = pos;
                text_row = wrap_line;
                *line = '-';
                text_mode = 1;
            }
            line += cnt;
            pos += cnt;
            text += cnt;
        } else
            break;
    }
    while (*text == ' ')
        text++;
    if (*text == '\r')
        text++;
    wrap_src = text;
    *line = 0;
    return 1;
}

int FAR code_len(char c)
{
    if (c == 1)
        return wstrlen(alt_text);
    else if (c == 2)
        return 8;
    return 0;
}

char *FAR code_text(char c)
{
    if (c == 1)
        return alt_text;
    else if (c == 2)
        return date_string(clock_day);
    return 0;
}

int FAR wstrlen(register char *s)
{
    register int n;

    for (n = 0; *s; s++, n++)
        ;
    return n;
}

void FAR wcopy(register char *d, register char *s, int n)
{
    while (n--)
        *d++ = *s++;
}

void FAR wstrcpy(register char *d, register char *s)
{
    while (*d++ = *s++)
        ;
}
