/* cflags: /Os /Zi */
/* The setup screen, in text mode, for the three settings saved in the
 * configuration file: CS:DCE2-E128.  Names are provisional; text is the
 * game's own, referred to by address. */

extern int mouse_present, video_mode, cyber_no_draw;   /* saved together */
extern int setup_col, setup_row;
extern int setup_rows[];
extern char *setup_opts0[], *setup_opts1[], *setup_opts2[];
extern unsigned char far setup_attrs[2][2];  /* [cursor on it][chosen] */
extern int text_attr;
extern char setup_msg0[], setup_msg1[], setup_msg2[];
extern char setup_title0[], setup_title1[], setup_title2[];
extern char setup_head0[], setup_head1[], setup_head2[];
extern char setup_help0[], setup_help1[], setup_help2[], setup_help3[];
extern char setup_cfg[];

extern void set_video_mode(int);
extern void set_cursor(int, int);
extern int key_waiting(void);
extern unsigned _bios_keybrd(unsigned);
extern int tolower(int);
extern int save_file(char *, char far *, int);

void setup_draw(void);
void setup_show(void);
int get_key(void);
void set_attr(int);
void text_at(int, int, char *);

void setup_screen(void)
{
    int key;

    set_video_mode(3);
    mouse_present = 0;
    video_mode = 0;
    cyber_no_draw = 0;
again:
    set_cursor(0, 0);
    setup_draw();
    while (setup_show(), (key = get_key() & 0xff00) != 0x3b00) {
        switch (key) {     /* scan codes */
        case 0x4800:
            if (--setup_row < 0)
                setup_row = setup_rows[setup_col] - 1;
            break;
        case 0x5000:
            if (setup_rows[setup_col] <= ++setup_row)
                goto first_row;
            break;
        case 0x4d00:
            if (++setup_col >= 3)
                setup_col = 0;
        first_row:
            setup_row = 0;
            break;
        case 0x4b00:
            if (--setup_col < 0)
                setup_col = 2;
            goto first_row;
        case 0x1c00:
        case 0x3900:
            switch (setup_col) {
            case 0:
                mouse_present = setup_row;
                break;
            case 1:
                video_mode = setup_row;
                break;
            case 2:
                cyber_no_draw = setup_row;
                break;
            }
            break;
        }
    }
    set_attr(7);
    text_at(22, 9, setup_msg0);
    set_cursor(22, 28);
    do {
        key = get_key() & 0xff;
        key = tolower(key);
    } while (key != 'n' && key != 'y');
    if (key == 'n')
        goto again;
    text_at(23, 9, setup_msg1);
    set_cursor(23, 31);
    do {
        key = get_key() & 0xff;
        key = tolower(key);
    } while (key != 'n' && key != 'y');
    if (key == 'y' && save_file(setup_cfg, (char far *)&mouse_present, 6)) {
        text_at(22, 9, setup_msg2);
        get_key();
        goto again;
    }
}

void setup_draw(void)
{
    int far *p;
    int n;

    p = (int far *)0xb8000000L;
    n = 2000;
    do
        *p++ = 0x720;
    while (--n);
    set_attr(15);
    text_at(2, 33, setup_title0);
    text_at(5, 34, setup_title1);
    text_at(8, 9, setup_title2);
    set_attr(7);
    text_at(3, 33, setup_head0);
    text_at(6, 34, setup_head1);
    text_at(9, 9, setup_head2);
    text_at(18, 9, setup_help0);
    text_at(19, 9, setup_help1);
    text_at(20, 9, setup_help2);
    text_at(21, 9, setup_help3);
}

void setup_show(void)
{
    int i;

    for (i = 0; setup_opts0[i]; i++) {
        set_attr(setup_attrs[setup_col == 0 && setup_row == i][i == mouse_present]);
        text_at(i + 10, 13, setup_opts0[i]);
    }
    for (i = 0; setup_opts1[i]; i++) {
        set_attr(setup_attrs[setup_col == 1 && setup_row == i][i == video_mode]);
        text_at(i + 10, 33, setup_opts1[i]);
    }
    for (i = 0; setup_opts2[i]; i++) {
        set_attr(setup_attrs[setup_col == 2 && setup_row == i][i == cyber_no_draw]);
        text_at(i + 10, 57, setup_opts2[i]);
    }
}

int get_key(void)
{
    while (!key_waiting())
        ;
    return _bios_keybrd(0);
}

void set_attr(int a)
{
    text_attr = a << 8;
}

/* Write s on the text screen at row, col in the current attribute. */
void text_at(int row, int col, char *s)
{
    int far *p;

    p = (int far *)0xb8000000L;
    p += 80 * row + col;
    while (*s)
        *p++ = *s++ | text_attr;
}
