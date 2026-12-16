/* cflags: /Zi */
#include "port.h"
/* The options panel and what it leads to: CS:58C2-6BE0 (a whole
 * original source file, ending at a nop pad).
 * Names are provisional, chosen from how the values are used.
 * Text and tables are the game's own data, referred to by address. */

extern void open_window();
extern void close_window(void);
extern void draw_lines();
extern void panel_blank(int);
extern void panel_set_cursor(int, int);
extern void panel_reset_regions(void);
extern void panel_add_region();
extern int poll_input(void);
extern int get_key_event(void);
extern void load_resource(char *, void FAR *);
extern char *nth_string(char *, int);
i32 input_number();
extern void delay(int);
extern void FAR sound_event(int);
#ifdef PLAT_DOS
extern int rand(void);
#endif
int pick_list(char *, int, int *);
#ifdef PLAT_DOS
extern char *strcat(char *, char *);
#endif
extern int list_entries(int *, int);
void input_text(char *, int, int, int, int, int, int);
extern void panel_putc(int, int, char);
extern void win_putc(int, int, int);
extern int str_match(char *, char *);
void far_strcpy(char FAR *, char FAR *);
void far_memcpy(char FAR *, char FAR *, int);
#ifdef PLAT_DOS
extern int sprintf();
extern char *strcpy(char *, char *);
extern char *memset(char *, int, unsigned);
#endif
extern void update_mouse(void);
extern void wait_release(void);
char *FAR date_string(int);
void bank_move(int);
void bank_history(void);

extern i16 last_key;
extern char text_lines[];
extern char input_buf[];
extern char options_title[];
extern char check_res[];
extern char check_prompt[];
extern char check_ask[];
extern char check_wait[];
extern char check_wrong[];
extern char check_right[];
extern char info_res[];
extern char bank_title[];
extern char bank_heading[];
extern char bank_fmt1[];
extern char bank_fmt2[];
extern char bank_ask[];
extern char history_title[];
extern char history_kind0[];
extern char history_kind1[];
extern char history_kind2[];
extern char history_kind3[];
extern char history_fmt[];
extern char date_fmt[];
extern char date_buf[];
extern char browse_res[];
extern char browse_title[];
extern char browse_fmt[];
extern char database_title[];
extern char database_regions[3][12];
extern char others_res[];
extern char others_title[];
extern char names_title[];
extern char list_fmt0[];
extern char list_fmt1[];
extern char list_more0[];
extern char list_more1[];
extern char alt_text[];
extern char list_exit_region[12];
extern char list_more_region[12];
extern char names_prompt[];
extern char names_regions[2][12];
extern char names_key1[];
extern char names_key2[];
extern char first_name[];
extern i16 names_bonus;
extern unsigned char clock_event;
DOS_LAYOUT_BEGIN
struct entry {
    u16 var;                    /* DS address of a flag: the entry is shown
                                   while it compares with val */
    char val;
    unsigned char flags;        /* 0x80: date it; low 4 bits: kind */
    char name[9];
    char text[13];              /* 1 in text[0]: show alt_text instead */
    char text2[14];
};
DOS_LAYOUT_END
extern struct entry FAR entries[];
DOS_LAYOUT_BEGIN
struct region {
    i16 x0, y0, x1, y1;
    i16 value;
    i16 key;
};
DOS_LAYOUT_END
extern char bank_regions[4][12];
extern i32 drain_timer;
extern i32 bank_balance;
extern u16 bank_due;
extern unsigned char clock_day;
extern unsigned char bank_log_pos;
DOS_LAYOUT_BEGIN
struct bank_entry {
    unsigned char type;         /* day, with 0x40 for a deposit */
    i32 amount;
};
DOS_LAYOUT_END
extern struct bank_entry bank_log[4];
extern unsigned char check_shift[16];
extern unsigned char check_row[16];
extern i16 check_codes[];
extern char options_regions[5][12];

void options_none(void);
void check_code(void);
void show_info(void);
void bank_menu(void);
void browse_entries(void);
void database_menu(void);
void browse_others(void);
void enter_names(void);

void options_menu(void)
{
    int n;
    int fin;
    int key;

    fin = 0;
    open_window(2);
    options_none();
    check_code();
    while (!fin) {
        panel_blank(1);
        panel_set_cursor(8, 8);
        draw_lines(options_title, 1);
        panel_reset_regions();
        for (n = 0; n != 5; n++)
            panel_add_region(options_regions[n]);
        last_key = 0;
        poll_input();
        while ((key = get_key_event()) == -1)
            poll_input();
        switch (key) {
        case 0:
            fin = 1;
            break;
        case 1:
            show_info();
            break;
        case 2:
            bank_menu();
            break;
        case 3:
            browse_entries();
            break;
        case 4:
            database_menu();
            break;
        }
    }
    close_window();
}

/* Ask for the code for three random entries of the manual's table,
 * until the right one is given. */
void check_code(void)
{
    i32 l;
    int k;
    int j;
    int i;
    int ans;

    load_resource(check_res, (void FAR *)text_lines);
retry:
    panel_blank(1);
    panel_set_cursor(8, 8);
    draw_lines(check_prompt, 2);
    i = rand() & 15;
    j = rand() & 15;
    k = rand() & 15;
    panel_set_cursor(96, 24);
    draw_lines(nth_string(text_lines, i), 2);
    panel_set_cursor(96, 32);
    draw_lines(nth_string(text_lines, j + 16), 2);
    panel_set_cursor(96, 40);
    draw_lines(nth_string(text_lines, k + 32), 2);
    panel_set_cursor(8, 56);
    draw_lines(check_ask, 2);
    panel_set_cursor(208, 56);
    if (input_number(6, 0) == -1L)
        goto retry;
    panel_set_cursor(88, 88);
    draw_lines(check_wait, 2);
    ans = (check_shift[k] + i - j) & 15;
    ans += check_row[k] << 4;
    ans = check_codes[ans];
    j = i = 0;
    for (; input_buf[i] != '<'; i++) {
        j <<= 3;
        j += input_buf[i] - '0';
    }
    delay(20);
    panel_set_cursor(88, 88);
    if (j != ans) {
        draw_lines(check_wrong, 2);
        sound_event(6);
        goto retry;
    } else {
        draw_lines(check_right, 2);
        sound_event(11);
    }
}

/* The options screen's do-nothing entry: an empty body compiles to a
 * lone ret, even under /Zi (only "return;" would add a frame). */
void options_none(void)
{
}

void show_info(void)
{
    char *p;

    load_resource(info_res, (void FAR *)text_lines);
    p = text_lines;
    panel_blank(1);
    panel_set_cursor(8, 8);
    draw_lines(p, 1);
    while (*p++)
        ;
    draw_lines(p, 0);
}

void bank_settle(void);
void bank_deposit(void);
void bank_withdraw(void);

void bank_menu(void)
{
    char o[12];
    int n;
    int fin;
    int key;

    fin = 0;
    bank_settle();
    while (!fin) {
        panel_blank(1);
        panel_set_cursor(8, 8);
        draw_lines(bank_title, 1);
        panel_set_cursor(72, 24);
        draw_lines(bank_heading, 2);
        sprintf(o, bank_fmt1, drain_timer);
        panel_set_cursor(80, 32);
        draw_lines(o, 2);
        sprintf(o, bank_fmt2, bank_balance);
        panel_set_cursor(232, 32);
        draw_lines(o, 2);
        panel_reset_regions();
        for (n = 0; n != 4; n++)
            panel_add_region(bank_regions[n]);
        last_key = 0;
        poll_input();
        while ((key = get_key_event()) == -1)
            poll_input();
        switch (key) {
        case 0:
            fin = 1;
            break;
        case 1:
            bank_deposit();
            break;
        case 2:
            bank_withdraw();
            break;
        case 3:
            bank_history();
            break;
        }
    }
}

/* Pay what is due out of the account, and log the payment. */
void bank_settle(void)
{
    unsigned amt;

    if (bank_due) {
        if (bank_balance >= bank_due) {
            bank_balance -= amt = bank_due;
            bank_due = 0;
        } else if (bank_balance == 0)
            return;
        else {
            bank_due -= amt = bank_balance;
            bank_balance = 0;
        }
        bank_log[bank_log_pos].type = clock_day & 0x3f | 0xc0;
        bank_log[bank_log_pos].amount = amt;
        bank_log_pos = (bank_log_pos + 1) & 3;
    }
}

void bank_deposit(void)
{
    bank_move(1);
}

void bank_withdraw(void)
{
    bank_move(-1);
}

/* Move money between cash and the account: dir 1 deposits, -1 withdraws. */
void bank_move(int dir)
{
    i32 n;
    i32 amt;

    panel_set_cursor(8, 48);
    draw_lines(bank_ask, 1);
    panel_set_cursor(128, 48);
    n = input_number(8, 0);
    if (n > 0) {
        amt = n;
        if (dir == 1 && n <= bank_balance || dir == -1 && n <= drain_timer) {
            n *= dir;
            bank_balance -= n;
            drain_timer += n;
            dir = (dir == 1) ? 0x40 : 0;
            bank_log[bank_log_pos].type = (char)dir | clock_day & 0x3f;
            bank_log[bank_log_pos].amount = amt;
            bank_log_pos = (bank_log_pos + 1) & 3;
        } else
            sound_event(6);
    }
}

/* List the last four entries of the account's log. */
void bank_history(void)
{
    char buf[40];
    int i;
    char kind[32];
    int pos;

    panel_set_cursor(8, 48);
    draw_lines(history_title, 1);
    pos = bank_log_pos;
    for (i = 0; i != 4; i++) {
        switch (bank_log[pos].type >> 6) {
        case 0:
            strcpy(kind, history_kind0);
            break;
        case 1:
            strcpy(kind, history_kind1);
            break;
        case 2:
            strcpy(kind, history_kind2);
            break;
        case 3:
            strcpy(kind, history_kind3);
            break;
        }
        sprintf(buf, history_fmt, date_string(bank_log[pos].type & 0x3f),
                kind, bank_log[pos].amount);
        panel_set_cursor(8, i * 8 + 56);
        draw_lines(buf, 1);
        pos = (pos + 1) & 3;
    }
    wait_release();
}

/* Read a number of up to len digits, shown with a '<' cursor.  -1 if
 * escape is pressed or nothing is typed. */
i32 input_number(int len, int mode, int x, int y)
{
    i32 l;
    int key;
    int cnt;
    char *p;

    p = input_buf;
    memset(input_buf, ' ', 32);
    p[len + 1] = 0;
    *p = '<';
    cnt = 0;
    do {
        if (mode == 0)
            draw_lines(p, 2);
        else
            draw_lines(p, x, y);
        update_mouse();
        if ((key = poll_input()) != 0) {
            key &= 0xff;
            if (key >= '0' && key <= '9') {
                if (cnt != len) {
                    p[cnt++] = key;
                    p[cnt] = '<';
                }
            } else if (key == 8) {
                if (cnt) {
                    p[cnt] = ' ';
                    p[--cnt] = '<';
                }
            } else if (key == 0x1b)
                return -1;
        }
    } while (key != '\r');
    if (cnt == 0)
        return -1;
    l = 0;
    for (len = 0; len != cnt; len++) {
        l *= 10;
        l += p[len] - '0';
    }
    return l;
}

/* Pick entries from a list and show each one's name, date and text. */
void browse_entries(void)
{
    int cur;
    int i;
    int ent;
    char msg[40];
    int rc;
    char *s;
    char b[32];
    char a[32];

    cur = 0;
    load_resource(browse_res, (void FAR *)text_lines);
    while ((rc = pick_list(browse_title, 0, &cur)) != -1) {
        ent = rc;
        s = text_lines;
        for (i = 0; i != ent; i++)
            while (*s++)
                ;
        panel_blank(1);
        panel_set_cursor(8, 8);
        far_strcpy((char FAR *)a, entries[ent].name);
        far_strcpy((char FAR *)b, entries[ent].text);
        sprintf(msg, browse_fmt, a, b);
        draw_lines(msg, 1);
        draw_lines(s, 0);
    }
}

void database_menu(void)
{
    int n;
    int fin;
    int key;

    fin = 0;
    while (!fin) {
        panel_blank(1);
        panel_set_cursor(8, 8);
        draw_lines(database_title, 1);
        panel_reset_regions();
        for (n = 0; n != 3; n++)
            panel_add_region(database_regions[n]);
        last_key = 0;
        poll_input();
        while ((key = get_key_event()) == -1)
            poll_input();
        switch (key) {
        case 0:
            fin = 1;
            break;
        case 1:
            browse_others();
            break;
        case 2:
            enter_names();
            break;
        }
    }
}

/* As browse_entries, for the second kind of entry: name and text only. */
void browse_others(void)
{
    int cur;
    int i;
    int rc;
    char *s;
    char a[32];

    cur = 0;
    load_resource(others_res, (void FAR *)text_lines);
    while ((rc = pick_list(others_title, 1, &cur)) != -1) {
        s = text_lines;
        for (i = 0; i != rc; i++)
            while (*s++)
                ;
        panel_blank(1);
        panel_set_cursor(8, 8);
        far_strcpy((char FAR *)a, entries[rc + 21].name);
        draw_lines(a, 1);
        draw_lines(s, 0);
    }
}

/* Ask for two lines of text; the right pair, once, pays 10000 into the
 * account. */
void enter_names(void)
{
    i32 spare;
    int key;

    panel_blank(1);
    panel_set_cursor(8, 8);
    draw_lines(names_title, 1);
    memset(text_lines, ' ', 12);
    text_lines[12] = 0;
    input_text(text_lines, 64, 48, 12, 1, 13, 0);
    strcpy(first_name, text_lines);
    memset(text_lines, ' ', 114);
    input_text(text_lines, 8, 64, 38, 3, 27, 0);
    panel_reset_regions();
    panel_add_region(names_regions[0]);
    panel_add_region(names_regions[1]);
    panel_set_cursor(8, 24);
    draw_lines(names_prompt, 1);
    last_key = 0;
    poll_input();
    while ((key = get_key_event()) == -1)
        poll_input();
    if (key == 0 && str_match(first_name, names_key1)
        && str_match(text_lines, names_key2) && !names_bonus) {
        names_bonus = 1;
        clock_event = 0;
        bank_log[bank_log_pos].type = clock_day & 0x3f | 0x80;
        bank_log[bank_log_pos].amount = 10000;
        bank_log_pos = (bank_log_pos + 1) & 3;
        bank_balance += 10000;
    }
}

/* Let the player pick one of the visible entries of a kind, five to a
 * page starting at *top.  The entry's number, or -1 to leave.
 * The odd local names give the frame layout the original has (MSC 5.0
 * orders locals by a hash of their names). */
int pick_list(char *title, int kind, int *top)
{
    int nshown;
    struct region regsl[5];
    int lista[32];
    int firstd;
    int keyd;
    int id;
    char lined[40];
    struct entry FAR *eh;
    int fin;
    int counta;
    struct entry FAR *base;
    struct region *ra;
    char c[32];
    char b[32];
    char a[32];

    fin = 0;
    if (kind == 0)
        base = entries;
    else
        base = entries + 21;
    counta = list_entries(lista, kind);
    firstd = *top;
    while (!fin) {
        panel_blank(1);
        panel_set_cursor(8, 8);
        draw_lines(title, 1);
        panel_reset_regions();
        nshown = (counta - firstd > 5) ? 5 : counta - firstd;
        for (ra = regsl, id = 0; id < 5; id++, ra++) {
            panel_set_cursor(8, id * 8 + 40);
            if (id < nshown) {
                eh = base + lista[firstd + id];
                if (kind == 0) {
                    far_strcpy((char FAR *)a, eh->name);
                    far_strcpy((char FAR *)b, eh->text);
                    sprintf(lined, list_fmt0, id + 1, a, b);
                } else {
                    far_strcpy((char FAR *)a, eh->name);
                    if (eh->text[0] == 1)
                        strcpy(b, alt_text);
                    else
                        far_strcpy((char FAR *)b, eh->text);
                    far_strcpy((char FAR *)c, eh->text2);
                    sprintf(lined, list_fmt1, id + 1, a, b, c);
                }
                ra->x0 = 8;
                ra->y0 = id * 8 + 44;
                ra->x1 = 311;
                ra->y1 = id * 8 + 51;
                ra->value = id;
                ra->key = id + '1';
                panel_add_region(ra);
            } else
                lined[0] = 0;
            draw_lines(lined, 1);
        }
        panel_add_region(list_exit_region);
        strcpy(a, list_more0);
        if (counta > 5) {
            strcat(a, list_more1);
            panel_add_region(list_more_region);
        }
        panel_set_cursor(120, 88);
        draw_lines(a, 2);
        last_key = 0;
        poll_input();
        while ((keyd = get_key_event()) == -1)
            poll_input();
        if (keyd == 10)
            return -1;
        else if (keyd != 11) {
            *top = firstd;
            return lista[firstd + keyd];
        }
        firstd += nshown;
        if (firstd == counta)
            firstd = 0;
    }
}

/* List the entries of one kind (0: the first 21, otherwise the rest)
 * that are visible now, dating any that are new. */
int list_entries(int *out, int kind)
{
    int i;
    struct entry FAR *e;
    int cnt;

    if (kind == 0)
        e = entries;
    else
        e = entries + 21;
    for (cnt = i = 0; i != 32; i++, e++) {
        if (e->flags & 0x80) {
            far_strcpy(e->name, (char FAR *)date_string(clock_day));
            e->flags &= 0x7f;
        }
        switch (e->flags & 15) {
        case 0:
            out[cnt++] = i;
            break;
        case 2:
            if (*DS_PTR(e->var) != e->val)
                out[cnt++] = i;
            break;
        case 1:
            if (*DS_PTR(e->var) > e->val)
                out[cnt++] = i;
            break;
        case 3:
            i = 31;
            break;
        }
    }
    return cnt;
}

/* The date of the given day of the game, as text. */
char *FAR date_string(int day)
{
    int m;
    int yr;
    int dd;

    dd = 16;
    m = 11;
    yr = 58;
    if (day <= 14)
        dd += day;
    else if (dd + day <= 61) {
        m = 12;
        dd = dd + day - 30;
    } else {
        yr = 59;
        m = 1;
        dd = dd + day - 61;
    }
    sprintf(date_buf, date_fmt, m, dd, yr);
    return date_buf;
}

void far_strcpy(char FAR *d, char FAR *s)
{
    while (*d++ = *s++)
        ;
}

void far_memcpy(char FAR *d, char FAR *s, register int n)
{
    while (n--)
        *d++ = *s++;
}

/* Edit a block of rows lines of cols characters in buf, at character
 * x, y, until endkey.  The cursor keys move; the character under the
 * cursor alternates with '<'.  mode 0 draws in the open panel, otherwise
 * in the window.  (Local names give the original frame layout.) */
void input_text(char *buf, int x, int y, int cols, int rows, int endkey, int mode)
{
    int flash;
    int cyb;
    int col;
    int oye;
    int oxf;
    int fin;
    int k;
    int ch;

    fin = 0;
    flash = 0;
    oye = cyb = oxf = col = 0;
    do {
        update_mouse();
        switch (k = poll_input()) {
        case 0:
            break;
        case 0x4800:
            if (--cyb < 0)
                cyb++;
            break;
        case 0x5000:
            if (++cyb == rows)
                cyb--;
            break;
        case 0x4b00:
            if (--col < 0)
                col++;
            break;
        case 0x4d00:
            if (++col == cols)
                col--;
            break;
        default:
            k &= 0x7f;
            if (k == endkey) {
                if (mode == 0)
                    panel_putc(oxf * 8 + x, oye * 8 + y, buf[oye * cols + oxf]);
                else
                    win_putc(buf[oye * cols + oxf], x + oxf, y + oye);
                fin = 1;
                break;
            } else if (k == '\r') {
                if (++cyb == rows)
                    cyb--;
                else
                    col = 0;
            } else if (k == 8) {
                if (--col >= 0)
                    buf[cyb * cols + col] = ' ';
                else
                    col++;
            } else if (k >= ' ') {
                buf[cyb * cols + col] = k;
                if (++col == cols) {
                    col = 0;
                    if (++cyb == rows) {
                        cyb--;
                        col = cols - 1;
                        buf[cyb * cols + col] = ' ';
                        k = ' ';
                    }
                }
                if (mode == 0)
                    panel_putc(col * 8 + x, cyb * 8 + y, k);
                else
                    win_putc(k, x + col, y + cyb);
            }
        }
        if (oxf != col || oye != cyb) {
            if (mode == 0)
                panel_putc(oxf * 8 + x, oye * 8 + y, buf[oye * cols + oxf]);
            else
                win_putc(buf[oye * cols + oxf], x + oxf, y + oye);
            oxf = col;
            oye = cyb;
        } else {
            if (flash || fin)
                ch = buf[oye * cols + oxf];
            else
                ch = '<';
            flash ^= 1;
            if (mode == 0)
                panel_putc(oxf * 8 + x, oye * 8 + y, ch);
            else
                win_putc(ch, x + oxf, y + oye);
        }
    } while (!fin);
}
