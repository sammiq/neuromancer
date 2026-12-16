/* cflags: /Zi */
#include "port.h"
/* Running software, cyberspace and ICE fights: CS:7E62-C2B9.
 * The original may have been split into more files here; no padding
 * shows where.
 * Names are provisional; the odd local names give the original frame
 * layout (MSC 5.0 orders locals by a hash of their names).  Text is the
 * game's own, referred to by address. */

extern void open_win(int, int, int, int, int, char FAR *);
extern void close_win(void);
extern void win_wipe(void);
extern void clear_regions(void);
DOS_LAYOUT_BEGIN
struct pt {i16 x, y;};
DOS_LAYOUT_END
extern i16 ice_2592;
extern char ice_hi[];
extern char ice_lo[];
extern char ice_left[];
extern char ice_right[];
extern void (*ice_fn[])();
extern char ice_48c9;
extern char ice_48cb;
extern unsigned char ice_mask[];
extern i16 ice_25b4;
extern i16 ice_soft;
extern char ice_6_msg[];
extern struct pt ice_path[];
extern unsigned char soft_uses[];
extern char ice_48ce;
extern i16 ice_a640;
DOS_LAYOUT_BEGIN
struct icept {i16 x, y, v;};
DOS_LAYOUT_END
extern struct icept ice_pts[];
extern unsigned char ice_odds2[];
extern char ice_c116_t[];
extern char ice_c116_f[];
extern char ice_res6[];
extern char ice_res7[];
extern void win_print_at(char *, int, int);
extern char ice_8cde;
extern char ice_lvl;
extern char *ice_tunes[];
extern char *ice_tune;
extern char *ice_note;
extern char ice_lvls[];
extern unsigned char FAR cyber_pix[];
#ifdef PLAT_DOS
extern void *memmove(void *, void *, unsigned);
#endif
void ice_bf63(void);
#ifdef PLAT_DOS
void ice_c07a();                /* no prototype: its callers widen */
#else
void ice_c07a(int, int, char);
#endif
extern void message_wait(char *);
void ice_c116(void);
void ice_bd96(void);
int ice_c0d6(int, int);
void ice_bebd(void);
extern void win_print_new(char *, int, int);
extern int wait_menu_event(int);
/* the key it leaves in al is used here (pick_target) */
extern unsigned char wait_release(void);
extern void FAR sound_event(int);
void add_key_region(int, int, int, int, int);

DOS_LAYOUT_BEGIN
struct region {
    i16 x0, y0, x1, y1;
    i16 value;
    i16 key;
};
DOS_LAYOUT_END
extern void win_add_region(struct region);
extern char *item_name(int);
#ifdef PLAT_DOS
extern int sprintf();
#endif
void copy_str(char *, char *);

int list_software(void);
int show_software(int, int);
void run_soft2(int);
void add_full_region(int, int, int, int, int, int);
void soft_wait(void);
extern char *next_thing(int);
void show_thing(int, int, int, int, int);
void run_soft3(void);
void run_soft4(void);
void run_soft7(void);
extern int input_line(char *, int, int, int);
#ifdef PLAT_DOS
extern int strcmpi(char *, char *);     /* elsewhere: port.h, compat.c */
#endif
extern void load_resource(char *, void FAR *);
extern void far_strcpy(char FAR *, char FAR *);
void show_text(int);
void text_menu(void);
void text_toggle(void);
void run_soft15(void);
int can_connect(int);
int pick_target(void);
void jack_in(void);
extern void cyber_setup(int);
extern void free_layer(int);
extern void close_window(void);
void cyber_init(void);
DOS_LAYOUT_BEGIN
struct sprite {
    i16 x, y;
    i16 w, h;
};
DOS_LAYOUT_END
extern void load_anim(char *, void FAR *);
extern void load_bank(int);
extern void place_sprite(int, int, int, struct sprite FAR *, int);
extern void flush_cursor(void);
void load_site_sprites(void);
void draw_hbar(int);
void draw_vbar(int);
void fill_rect(int, int, int, int, int);
extern void show_rect_pic(int, int, int, int);
void cyber_be63(void);
void cyber_draw(void);
void cyber_place(void);
void cyber_enter(void);
void ice_setup(void);
void ice_show(void);
int ice_fight(void);
void ice_b555(void);
void ice_b3de(void);
#ifdef PLAT_DOS
extern int rand(void);
#endif
void ice_ba4c(void);
void ice_bac8(void);
void ice_bb5d(int, unsigned char);
void ice_bf2c(void);
extern void ice_bc49(void);
void ice_b43e(void);
void ice_b346(void);
void ice_b25e(void);
void ice_b2e2(void);
void ice_cb(void);
void ice_launch(void (*)(), int);
void ice_b683(int, int, char *);
void ice_b6cf(void);
void ice_b831(int);
void ice_b8c3(int);
void ice_b98e(int);
void ice_b591(void);
void ice_end(int);
void ice_ae8c(void);
void ice_beb5(void);
void ice_say(int);
void ice_final(void);
void ice_after(void);
void cyber_step(void);
extern void draw_sprite(int, int, int, char FAR *, int);
void draw_grid(int, int);
int draw_site(int, int, int);
extern void draw_cursor();     /* (layer, x, y, sprite, flag) here */
void cyber_move(void);
extern void read_walk_key(void);
void cyber_key2(void);
extern void game_options(void);
void cyber_key5(void);
extern void start_delay(int);
extern int delay_done(void);
extern void update_mouse(void);
int run_link(int);
#ifdef PLAT_DOS
extern char *strupr(char *);
#endif
#ifdef PLAT_DOS
extern int strcmp(char *, char *);
#endif
extern int find_resource(char *);
extern void win_set_clip(int, int, int, int);
#ifdef PLAT_DOS
extern int tolower(int);
#endif
extern int mouse_in_region(struct region *);
extern void flash_first_region(void);
extern void inv_use(void);
void run_script(int);
void script_line(int, int, int, int);
void script_op4(unsigned char *);
extern void win_print(char *, int, int, int);
extern int get_menu_event(void);
extern int poll_input(void);
void script_op5(unsigned char *);
void script_op8(unsigned char *);
extern void delay(int);
extern int add_item();
extern void show_layer(int);
extern void open_window();     /* called with one argument here */
extern void reset_rooms(void);
extern void load_walk(void);
extern void enter_room(void);
extern void go_room(int);
unsigned char *script_op15(unsigned char *);
int collect_records(char *, char *);
char *record_name(char *);
#ifdef PLAT_DOS
extern char *strcpy(char *, char *);
#endif
extern char *FAR date_string(int);
#ifdef PLAT_DOS
extern void printf(char *);
#endif
extern void quit_game(void);
void records_clear(void);
int collect_msgs(unsigned char *, char *);
int choose(int, int, void (*)(), void (*)(), int, int, int);
#ifdef PLAT_DOS
extern int toupper(int);
#endif
void msg_line();
void msg_extra();
extern void win_blank_line(int);
extern char *nth_string(char *, int);
extern void FAR site_handler();

extern i16 no_tail;             /* also: no software of the kinds below */
extern i16 soft_list[];
extern char levels[];
extern char cur_soft;
extern char cur_soft_level;
extern char soft_title[];
extern char soft_none[];
extern char soft_more[];
extern char soft_exit[];
extern char soft_bad_title[];
extern char soft_bad[];
extern char soft_line_fmt[];
extern char soft_blank[];
extern char soft_level_fmt[];
extern unsigned char item_flags[];
extern char thing_msg_index[];
extern char *thing_msgs[];
extern char thing_title[];
extern char soft_wait_msg[];
extern u16 soft_power[];
extern char s3_title[];
extern char s3_none[];
extern char s3_done[];
extern char s3_fail[];
extern char s4_title[];
extern char s4_none[];
extern char s4_done[];
extern char s4_fail[];
extern char s4_wrong[];
extern char frame_line[];
extern char *s7_words[];
extern char *s7_answers[];
extern unsigned char s7_need[];
extern char s7_title[];
extern char s7_prompt[];
extern char s7_ok[];
extern char s7_unknown[];
extern i16 have_text;
extern unsigned char text_num;
extern char text_res_fmt[];
extern char FAR text_buf[];
extern char text_title[];
extern char text_flag;
extern unsigned char text_sel;
extern char text_on[];
extern char text_off[];
extern char text_res_fmt2[];
extern char s15_line1[];
extern char s15_line2[];
extern char s15_line3[];
extern char s15_line4[];
extern char s15_line5[];
extern unsigned char last_item;
extern char item_room[];
extern i16 clock_stopped;
extern char link_buf[];
extern char link_names[];
extern unsigned char link_need[];
extern i16 link_sel;
extern i16 link_mode;
extern char link_title[];
extern char link_prompt[];
extern char link_unknown[];
extern char link_too_low[];
DOS_LAYOUT_BEGIN
struct site {
    char pad0;
    unsigned char branches;     /* how many entries the word list has */
    char pad[4];
    i16 lines;                  /* offsets into the script */
    i16 pad2;
    i16 words;
    i16 targets;
    i16 script;
    u16 state;                  /* DS offset of link_state */
    i32 handler;                /* far address of site_handler */
};
DOS_LAYOUT_END
extern struct site *cur_site;
extern char link_res_fmt[];
extern char text_lines[];
extern char link_state[];
extern i16 targets_top;
extern i16 target_picked;
extern i16 menu_lock;
extern unsigned char mouse_buttons;
extern i16 busy;
extern struct region screen_regions[];
extern unsigned char *script_base;
extern i16 script_branch;
extern i16 script_stop;
extern char script_more[];
extern char script_end_title[];
extern char script_end[];
extern i32 drain_timer;
extern char item_names[];
extern char drain_fmt[];
extern char thing_fmt[];
extern char pw_title[];
extern char pw_bad1[];
extern char pw_bad2[];
extern char pw_msg[];
extern char pw_ok[];
extern i16 n_choices;
extern i16 last_key;
extern char drain_fmt2[];
extern char s8_wait[];
extern char s8_none[];
extern char s8_full[];
extern char s8_ok[];
extern char s8_blank[];
extern char world_res[];
extern unsigned char FAR room_geoms[];
extern i16 FAR room_state[];
extern char *cur_op;
extern char rec_tab0[];
extern char rec_tab1[];
extern char rec_tab2[];
extern char rec_flag;
extern i16 rec_state;
extern char alt_text[];
extern char rec_exit[];
extern char rec_more[];
extern char rec_head[];
extern char rec_line_fmt[];
extern char rec_exit2[];
extern char rec_edit[];
extern char rec_label[];
extern char rec_info_fmt[];
extern char rec_fmt1[];
extern char rec_fmt2[];
extern char rec_key1[];
extern char rec_key2[];
extern char rec_key3[];
extern unsigned char *msg_base;
extern unsigned char msg_list[];
extern unsigned char *msg_op;
extern char msg_flag0;
extern char msg_flag1;
extern char msg_flag2;
extern unsigned char clock_day;
extern char expand_buf[];
extern char msg_exit[];
extern char msg_more[];
extern char msg_head1[];
extern char msg_head2[];
extern char msg_fatal[];
extern char msg_fmt1[];
extern char msg_fmt2[];
extern char msg_fmt3[];
extern char num_fmt[];
extern char pw_show_title[];
extern i16 health;
extern i16 player_dead;
extern char FAR cyber_images[];
extern char FAR *cyber_gfx;
extern i16 cyber_var1;
extern u16 cyber_var2;
extern char in_cyber;
extern char cyber_direct;
extern i16 cyber_var3;
extern i16 player_x;
extern i16 player_y;
extern i16 next_room;
extern unsigned char site_room[];
extern char mouse_centre;
extern unsigned char site_xpos[];
extern unsigned char site_pos[];
extern i16 pos_x[];
extern i16 pos_y[];
extern i16 cyber_x;
extern i16 walk_dir;
extern i16 cyber_steps;
extern i16 cyber_var4;
extern char cyber_auto;
extern char cyber_hold;
extern i16 dir_dx[];
extern i16 dir_dy[];
extern char pos_x_fmt[];
extern char pos_y_fmt[];
extern char zone_fmt[];
extern char FAR walk_images[];
extern char FAR cyber_img1[];
extern char FAR cyber_img2[];
extern char FAR cyber_img3[];
extern char FAR cyber_img4[];
extern char FAR cyber_img5[];
extern struct sprite FAR full_screen;
extern struct sprite FAR cyber_back;
extern struct sprite FAR cyber_panel;
extern char FAR *cyber_sprites[9];
extern struct sprite ice_blank;
extern char cyber_res1[];
extern char cyber_res2[];
extern char cyber_res3[];
extern char cyber_res4[];
extern i16 cyber_no_draw;
extern i16 grid_x;
extern i16 grid_y;
extern char cyber_map[][32];
extern i16 site_pos_fb[];
extern i16 site_pos_lr[];
extern i16 site_w[];
extern char FAR *site_sprites[];
extern char site_res[];
extern char ice_flag;
extern char ice_id;
extern char ice_beaten[];
extern char ice_var;
extern char ice_count;
extern i16 health_drain;
extern char deck_has[];
extern char ice_ask[];
extern char ice_48cd;
extern char ice_48e9;
extern char ice_timer;
extern unsigned char ice_tick;
extern char ice_48c6;
extern char ice_48c8;
extern char ice_pause;
extern unsigned char ice_4bfc;
extern char ice_state;
extern i16 health_max;
extern char ice_area[];
extern char ice_48d4;
extern char ice_252b;
extern char ice_252c;
extern char ice_data[];
extern char ice_spr[];
extern char ice_res[];
extern char ice_fmt[];
extern struct sprite FAR *ice_frames[];
extern struct sprite FAR *ice_pics[];
extern struct sprite FAR *ice_tab[];
extern char FAR ice_gfx[];
extern char ice_res1[];
extern char ice_res2[];
extern char ice_res3[];
extern char ice_res4[];
extern char ice_252a;
extern char ice_2529;
extern i16 ice_48bf;
extern char ice_48d3;
extern char ice_slots[];
extern char ice_4a61[];
extern char ice_252d;
extern i16 cyber_flip;
extern unsigned char ice_odds[];
extern char ice_miss[];
extern char ice_48c7;
extern char ice_res5[];
extern i16 ice_48bd;
extern i16 ice_48c3;
extern char ice_48eb;
extern char FAR ice_win[];
extern char ice_ask_t[];
extern char ice_ask_f[];
extern char ice_ask_q[];
extern unsigned char ice_spd[];
extern unsigned char ice_dir[];
extern char ice_48da[];
extern char ice_48dc[];
extern char *ice_ptr[];
extern char ice_48cc;
extern char deck_slots[];
extern char items[];
extern unsigned char FAR screen_buf[];   /* addressed from segment 1919 */

void software_menu(void)
{
    int topl;
    int selk;
    int next;
    int countb;
    int choice;

    open_win(6, 7, 17, 25, 6, (char FAR *)0);
    topl = 0;
    for (;;) {
        win_wipe();
        win_print_new(soft_title, 9, 0);
        clear_regions();
        if ((countb = list_software()) == 0) {
            sound_event(6);
            win_print_new(soft_none, 0, 2);
            wait_release();
            close_win();
            return;
        } else {
            if (countb > 4) {
                win_print_new(soft_more, 12, 5);
                add_key_region(12, 5, 4, 10, 'm');
            }
            win_print_new(soft_exit, 7, 5);
            add_key_region(7, 5, 4, 11, 'x');
            next = show_software(topl, countb);
            switch (choice = wait_menu_event(0)) {
            case 0:
            case 1:
            case 2:
            case 3:
                selk = choice + topl;
                if (no_tail) {
                    switch (soft_list[selk]) {
                    case 0x43:
                    case 0x44:
                    case 0x46:
                    case 0x47:
                    case 0x4b:
                    case 0x52:
                        sound_event(6);
                        win_wipe();
                        win_print_new(soft_bad_title, 9, 0);
                        win_print_new(soft_bad, 0, 3);
                        wait_release();
                        continue;
                    }
                }
                cur_soft = soft_list[selk] - 0x43;
                cur_soft_level = levels[cur_soft];
                switch (cur_soft) {
                case 2:
                    run_soft2(0);
                    cur_soft = -1;
                    break;
                case 3:
                    run_soft3();
                    cur_soft = -1;
                    break;
                case 4:
                    run_soft4();
                    cur_soft = -1;
                    break;
                case 7:
                    run_soft7();
                    cur_soft = -1;
                    break;
                case 15:
                    run_soft15();
                    break;
                }
                close_win();
                return;
            case 10:
                topl += next;
                if (topl == countb)
                    topl = 0;
                break;
            case 11:
                close_win();
                return;
            }
        }
    }
}

/* Fill soft_list with the software held (level not -1); how many. */
int list_software(void)
{
    int n;
    int i;

    for (i = n = 0; i != 16; i++)
        if (levels[i] != -1)
            soft_list[n++] = i + 0x43;
    return n;
}

/* Show four lines of soft_list from top, with levels; how many shown. */
int show_software(int top, int count)
{
    int showni;
    int i;
    char line[26];

    for (i = showni = 0; i != 4; i++) {
        sprintf(line, soft_line_fmt, soft_blank);
        if (count > top + i) {
            line[0] = i + '1';
            line[1] = '.';
            copy_str(&line[3], item_name(soft_list[top + i]));
            sprintf(&line[21], soft_level_fmt, levels[soft_list[top + i] - 0x43] + 1);
            add_key_region(0, i + 1, 24, i, i + '1');
            showni++;
        }
        win_print_new(line, 0, i + 1);
    }
    return showni;
}

/* Copy s without its terminator. */
void copy_str(char *d, char *s)
{
    while (*s)
        *d++ = *s++;
}

/* Add a window region w characters wide at x, y. */
void add_key_region(int x, int y, int w, int value, int key)
{
    struct region r;

    r.x0 = x;
    r.y0 = y;
    r.x1 = w;
    r.value = value;
    r.key = key;
    win_add_region(r);
}

void add_full_region(int x0, int y0, int x1, int y1, int value, int key)
{
    struct region r;

    r.x0 = x0;
    r.y0 = y0;
    r.x1 = x1;
    r.y1 = y1;
    r.value = value;
    r.key = key;
    win_add_region(r);
}

/* Go through the things found one at a time, describing each by its
 * kind. */
void run_soft2(int mode)
{
    int flags;
    int idxa;
    char *pf;
    int kind;

    win_wipe();
    for (;;) {
        if ((pf = next_thing(1)) == 0)
            break;
        kind = (flags = item_flags[*pf]) & 0xf;
        if (kind == 9 || kind == 11)
            idxa = 0;
        else if ((flags & 0x30) == 0x10)
            idxa = kind + 9;
        else if ((flags & 0x30) == 0x20)
            idxa = kind;
        else if (kind > 8)
            idxa = 0;
        else
            idxa = kind + 12;
        idxa = thing_msg_index[idxa];
        win_print_new(thing_title, 3, 0);
        show_thing(pf[0], pf[1], 0, 0, 2);
        win_print_new(thing_msgs[idxa], 0, 3);
        soft_wait();
        win_wipe();
    }
}

void soft_wait(void)
{
    win_print_new(soft_wait_msg, 3, 5);
    wait_release();
}

/* Clear the third byte of each thing found, if levels[3] is enough. */
void run_soft3(void)
{
    char *p;

    for (;;) {
        win_wipe();
        if ((p = next_thing(1)) == 0)
            break;
        win_print_new(s3_title, 9, 0);
        show_thing(p[0], p[1], 0, 0, 2);
        if (p[2] == 0)
            win_print_new(s3_none, 0, 3);
        else if ((unsigned char)p[2] <= soft_power[levels[3]]) {
            p[2] = 0;
            sound_event(11);
            win_print_new(s3_done, 0, 3);
        } else {
            sound_event(6);
            win_print_new(s3_fail, 0, 3);
        }
        soft_wait();
    }
}

/* The same for carried items of the right kinds, with levels[4]. */
void run_soft4(void)
{
    int id;
    char *p;

    for (;;) {
        if ((p = next_thing(0)) == 0)
            break;
        win_wipe();
        if ((id = *p) == 0)
            id = 0x7f;
        win_print_new(s4_title, 4, 0);
        show_thing(id, 0, 0, 0, 2);
        if (id == 0x53)
            goto ok;
        if (id < 0x1d)
            goto wrong;
        if (id > 0x34)
            goto wrong;
ok:
        if (p[2] == 0)
            win_print_new(s4_none, 0, 3);
        else if ((unsigned char)p[2] <= soft_power[levels[4]]) {
            p[2] = 0;
            sound_event(11);
            win_print_new(s4_done, 0, 3);
        } else {
            sound_event(6);
            win_print_new(s4_fail, 0, 3);
        }
        goto next;
wrong:
        win_print_new(s4_wrong, 0, 3);
next:
        soft_wait();
    }
}

/* Ask for a word; explain it if it is known and levels[7] is enough. */
void run_soft7(void)
{
    int i;

    for (;;) {
        win_wipe();
        win_print_new(s7_title, 7, 0);
        win_print_new(s7_prompt, 0, 1);
        if (input_line(frame_line, 0, 2, 16) == -1)
            break;
        for (i = 0; i != 20; i++) {
            if (strcmpi(s7_words[i], frame_line) == 0) {
                if (s7_need[i] <= (unsigned char)levels[7]) {
                    win_print_new(s7_answers[i], 0, 4);
                    win_print_new(s7_ok, 0, 3);
                } else
                    i = 20;
                break;
            }
        }
        if (i == 20)
            win_print_new(s7_unknown, 0, 3);
        soft_wait();
    }
}

/* Load the text resource on first use, then show it. */
void open_text(int menu)
{
    char name[16];

    if (have_text) {
        if (text_buf[0] == -1) {
            sprintf(name, text_res_fmt, text_num - 0x35);
            load_resource(name, (void FAR *)text_buf);
            show_text(1);
            return;
        }
        if (menu == 0)
            show_text(0);
        else
            text_menu();
    } else
        sound_event(6);
}

/* Step past n strings. */
char FAR *skip_strings(char FAR *p, int n)
{
    for (; n != 0; n--)
        while (*p++ != 0)
            ;
    return p;
}

/* Print text string n (counted from 0x15) at x, y. */
void print_text(int n, int x, int y)
{
    char FAR *p;
    char buf[256];

    p = skip_strings(text_buf, n - 0x15);
    far_strcpy((char FAR *)buf, p);
    win_print_new(buf, x, y);
}

/* The text's own menu: two programs run from it and the toggle. */
void show_text(int first)
{
    int spare;
    int choice;

    open_win(6, 7, 17, 24, 6, (char FAR *)0);
    if (first) {
        print_text(0x15, 0, 0);
        soft_wait();
    }
    for (;;) {
        win_wipe();
        win_print_new(text_title, 0, 2);
        print_text(0x16, 1, 0);
        clear_regions();
        add_key_region(3, 2, 18, 10, 'X');
        add_key_region(3, 3, 18, 1, '1');
        add_key_region(3, 4, 18, 2, '2');
        add_key_region(3, 5, 18, 3, '3');
        choice = wait_menu_event(0);
        win_wipe();
        switch (choice) {
        case 10:
            close_win();
            return;
        case 1:
            choice = levels[3];
            levels[3] = 0x37 - text_num;
            run_soft3();
            levels[3] = choice;
            break;
        case 2:
            run_soft2(text_num == 0x36);
            break;
        case 3:
            text_toggle();
            break;
        }
    }
}

void text_toggle(void)
{
    if (no_tail) {
        text_flag = 1;
        win_print_new(text_on, 2, 3);
        sound_event(11);
    } else {
        text_flag = 0;
        win_print_new(text_off, 2, 3);
        sound_event(6);
    }
    soft_wait();
}

/* Show text page text_sel in its own window. */
void text_menu(void)
{
    char name[16];

    if (!have_text)
        return;
    if (text_buf[0] == -1) {
        sprintf(name, text_res_fmt2, text_num - 0x35);
        load_resource(name, (void FAR *)text_buf);
    }
    open_win(6, 7, 17, 24, 6, (char FAR *)0);
    print_text(0x16, 1, 0);
    print_text(text_sel, 1, 1);
    soft_wait();
    close_win();
}

void set_text_sel(int n)
{
    text_sel = n;
    if (text_flag)
        text_menu();
}

/* Pick one of four settings; it stays the current program afterwards. */
void run_soft15(void)
{
    int ie;
    int choice;

    clear_regions();
    win_wipe();
    show_thing(0x52, 0, 0, 6, 0);
    win_print_new(s15_line1, 3, 1);
    win_print_new(s15_line2, 3, 2);
    win_print_new(s15_line3, 3, 3);
    win_print_new(s15_line4, 3, 4);
    win_print_new(s15_line5, 3, 5);
    cur_soft_level = -1;
    for (ie = 1; ie <= 4; ie++)
        add_key_region(3, ie + 1, 17, ie, ie + '0');
    add_key_region(3, ie, 17, 0, 'x');
    if ((choice = wait_menu_event(0)) != 0) {
        cur_soft_level = choice - 1;
        cur_soft = 15;
    } else
        cur_soft = -1;
}

/* Connect to a site by name, or go straight in when that is possible. */
void link_connect(char *p)
{
    int i;
    char *name;

    open_win(6, 1, 16, 20, 3, (char FAR *)0);
    if ((last_item == 0x53 || item_room[last_item] != -1) && p[1] >= 6) {
        win_print_new(link_title, 0, 1);
        add_key_region(0, 1, 20, 0, '1');
        add_key_region(0, 2, 20, 1, '2');
        if ((i = wait_menu_event(0)) == 0)
            goto again;
        else {
            clock_stopped = 1;
            close_win();
            jack_in();
            clock_stopped = 0;
            return;
        }
    } else {
again:
        win_wipe();
        show_thing(p[0], p[1], p[2], 4, 0);
        win_print_new(link_prompt, 0, 1);
        if (input_line(link_buf, 0, 2, 16) == -1) {
quit:
            close_win();
            clock_stopped = 0;
            return;
        }
        if (link_buf[0] == 0)
            goto quit;
        name = link_names;
        for (i = 0; i != 23; i++) {
            if (strcmpi(name, link_buf) == 0)
                break;
            while (*name++ != 0)
                ;
        }
        if (i == 23) {
            sound_event(6);
            win_print_new(link_unknown, 0, 1);
            wait_release();
            goto again;
        } else if ((unsigned char)p[1] >= link_need[i]) {
            close_win();
            if (can_connect(link_sel = i)) {
                clock_stopped = 1;
                link_mode = 3;
                run_link(pick_target());
                close_win();
            }
            clock_stopped = 0;
            return;
        } else {
            sound_event(6);
            win_print_new(link_too_low, 0, 1);
            wait_release();
            goto again;
        }
    }
    clock_stopped = 0;
}

/* Load the site's resource, if there is one; whether there was. */
int can_connect(int n)
{
    char name[32];

    sprintf(name, link_res_fmt, n);
    if (find_resource(name)) {
        load_resource(name, (void FAR *)text_lines);
        cur_site->state = DS_OFF(link_state);
#ifdef PLAT_DOS
        cur_site->handler = (i32)site_handler;
#else
        cur_site->handler = (i32)PLAT_TRAP_SEG << 16;
#endif
        return 1;
    }
    return 0;
}

/* Show the site's targets and wait until one is picked. */
int pick_target(void)
{
    int saved;
    int c;

    open_win(6, 1, 1, 38, 16, (char FAR *)0);
    win_set_clip(0, 2, 38, 14);
    targets_top = 0;
    run_script(cur_site->targets);
    if (!busy)
        return 0;
    target_picked = 0;
again:
    if (target_picked)
        goto done;
    c = tolower(wait_release());
    if (mouse_buttons & 1) {
        if (mouse_in_region(&screen_regions[0])) {
            saved = menu_lock;
            menu_lock = 1;
            flash_first_region();
            inv_use();
            menu_lock = saved;
            goto again;
        }
        goto done;
    }
    if (c == 'i' && !no_tail) {
        saved = menu_lock;
        menu_lock = 1;
        flash_first_region();
        inv_use();
        menu_lock = saved;
        goto again;
    }
done:
    return target_picked;
}

/* Run the site script from offset start until its end (0xff). */
void run_script(int start)
{
    unsigned char op;
    int saved;
    unsigned char *pc;

    saved = menu_lock;
    menu_lock = 1;
    pc = start + script_base;
    for (;;) {
        if ((op = *pc) != 0xff && busy) {
            switch (op) {
            case 0:
                script_line(pc[1], pc[2], pc[3], 1);
                pc += 4;
                break;
            case 1:
                script_line(pc[1], 0, 15, 0);
                if (pc[3])
                    wait_release();
                pc += 4;
                break;
            case 2:
                pc += 5;
                break;
            case 3: {
#ifdef PLAT_DOS
                char FAR *fn;

                fn = (char FAR *)script_base;
                fn += (pc[2] << 8) + pc[1];
                (*(void (FAR *)())fn)();
#else
                plat_run_code(DS_OFF(script_base) + (pc[2] << 8) + pc[1]);
#endif
                pc += 3;
                break;
            }
            case 4:
                script_op4(pc);
                pc += 8;
                break;
            case 5:
                script_op5(pc);
                pc += 5;
                break;
            case 6:
                win_print_new(script_more, 4, 15);
                pc++;
                break;
            case 7:
                win_wipe();
                pc++;
                break;
            case 8:
                script_op8(pc);
                pc += 6;
                break;
            case 9:
                pc += script_branch * 2 + 1;
                pc = (pc[1] << 8) + pc[0] + script_base;
                break;
            case 10: {
                unsigned char *v;

                v = (pc[2] << 8) + pc[1] + (unsigned char *)link_state;
                *v = pc[3];
                pc += 4;
                break;
            }
            case 11:
                wait_release();
                pc++;
                break;
            case 12:
                pc++;
                break;
            case 13:
                pc++;
                break;
            case 14: {
                unsigned char *v;

                v = (pc[2] << 8) + pc[1] + (unsigned char *)link_state;
                if (pc[3] == *v)
                    pc += 5;
                else
                    pc += pc[4] + 5;
                break;
            }
            case 15:
                pc = script_op15(pc);
                break;
            }
        } else {
            if (script_stop) {
                menu_lock = saved;
                return;
            }
            if (!busy) {
                sound_event(6);
                if (targets_top++ == 0) {
                    win_wipe();
                    win_print_new(script_end_title, 12, 4);
                    win_print_new(script_end, 4, 15);
                    wait_release();
                }
            }
            menu_lock = saved;
            return;
        }
    }
    menu_lock = saved;
}

/* Print item id's name (and a level, or the cash for id 0x7f). */
void show_thing(int id, int n, int flag, int x, int y)
{
    int kb;
    char *namek;
    char marka;
    char buf[40];

    if (id == 0x7f) {
        sprintf(buf, drain_fmt, drain_timer);
        win_print_new(buf, x, y);
    }
    for (kb = id, namek = item_names; kb != 0; kb--)
        while (*namek++ != 0)
            ;
    if (!(item_flags[id] & 0xc0)) {
        marka = flag ? '-' : ' ';
        sprintf(buf, thing_fmt, marka, namek, n);
        win_print_new(buf, x, y);
    } else
        win_print_new(namek, x, y);
}

/* Ask for a password (unless given) and run the script branch it opens. */
int run_link(int given)
{
    char *pi;
    int i;

    i = 0;
    if (!busy)
        return -1;
    if (given)
        goto found;
    win_wipe();
    win_print_new(pw_title, 11, 2);
    if (input_line(link_buf, 11, 4, 11) == -1) {
bad:
        sound_event(6);
        win_print_new(pw_bad1, 12, 6);
        win_print_new(pw_bad2, 4, 15);
        wait_release();
        return -1;
    } else {
        pi = cur_site->words + script_base;
        for (i = 0; *pi != 0; i++) {
            strupr(link_buf);
            if (strcmp(pi, link_buf) == 0) {
found:
                script_branch = i;
                pw_msg[18] = i + '1';
                win_print_new(pw_msg, 5, 6);
                win_print_new(pw_ok, 4, 15);
                wait_release();
                targets_top = 0;
                run_script(cur_site->script);
                return;
            }
            while (*pi++ != 0)
                ;
        }
        goto bad;
    }
}

/* Connect again to the last site and go straight to its last branch. */
void relink(void)
{
    if (can_connect(link_sel)) {
        script_branch = cur_site->branches - 1;
        pick_target();
        targets_top = 0;
        run_script(cur_site->script);
        close_win();
    }
}

/* Print script line n (from the site's line list). */
void script_line(int n, int x, int y, int reset)
{
    int i;
    char *p;

    p = cur_site->lines + script_base;
    for (i = 0; i != n; i++)
        while (*p++ != 0)
            ;
    win_print(p, x, y, reset);
}

/* A menu step: show its regions, wait for a choice, run that branch. */
void script_op4(unsigned char *op)
{
    int savede;
    struct region rg;
    int i;
    i16 *q;

    q = (i16 *)(op + 2);
    savede = n_choices;
    n_choices = op[1];
    for (;;) {
        run_script(q[2]);
        op = q[0] + script_base;
        clear_regions();
        for (i = 0; i != n_choices; i++) {
            rg.x0 = op[0];
            rg.y0 = op[1];
            rg.x1 = op[2];
            rg.y1 = op[3];
            rg.value = i;
            rg.key = op[4];
            win_add_region(rg);
            op += 5;
        }
        last_key = 0;
        while ((i = get_menu_event()) == -1) {
            poll_input();
            if (link_sel == 0x15 && n_choices == 3 && menu_lock) {
                sprintf(frame_line, drain_fmt2, drain_timer);
                win_print_new(frame_line, 9, 3);
            }
            if (!busy) {
                i = 0;
                break;
            }
        }
        if (i == 0) {
            n_choices = savede;
            return;
        } else
            run_script(((i16 *)(q[1] + script_base))[i - 1]);
    }
    n_choices = savede;
}

/* Offer the script's items for the taking. */
void script_op8(unsigned char *op)
{
    unsigned char *levs;
    int count;
    int i;
    i16 *qb;
    unsigned char *items;

    count = op[1] - 1;
    qb = (i16 *)(op + 2);
    items = qb[0] + script_base;
    levs = qb[1] + script_base;
    clear_regions();
    add_key_region(13, 4, 16, 0, 'x');
    for (i = 0; i != count; i++)
        add_key_region(13, i + 5, 16, i + 1, i + '1');
    for (;;) {
        if ((i = wait_menu_event(1)) == -1) {
            clear_regions();
            return;
        }
        if (i == 0) {
            clear_regions();
            return;
        } else {
            win_print_new(s8_wait, 0, 14);
            sound_event(3);
            delay(20);
            i--;
            if (items[i] == 0xff) {
                sound_event(6);
                win_print_new(s8_none, 17, 14);
                delay(20);
            } else if (!add_item(items[i], 1, levs[i], 0)) {
                sound_event(6);
                win_print_new(s8_full, 17, 14);
                delay(20);
            } else {
                win_print_new(s8_ok, 16, 14);
                delay(20);
            }
        }
        win_print_new(s8_blank, 0, 14);
    }
}

/* Reload the world and clear the rooms' state, for a new game. */
void reset_world(void)
{
    register int n;
    i16 FAR *p;

    load_resource(world_res, (void FAR *)room_geoms);
    for (n = 0x2140, p = room_state; n != 0; n--)
        *p++ = 0;
    for (n = 3; n <= 10; n++)
        show_layer(n);
    open_window(0);
    reset_rooms();
    load_walk();
    enter_room();
    go_room(0);
}

/* Browse (and maybe edit) one of the record tables; returns the script
 * position after the step's resource name. */
unsigned char *script_op15(unsigned char *op)
{
    int ck;
    int topk;
    int vh;
    int ie;
    char *recd;
    int zd;
    int n;
    char list[64];
    char *base;
    int ue;
    int count;

    cur_op = (char *)op + 1;
    switch (cur_op[2]) {
    case 0:
        base = rec_tab0;
        break;
    case 1:
        base = rec_tab1;
        break;
    case 2:
        base = rec_tab2;
        break;
    }
    if (cur_op[4] == 0)
        load_resource(cur_op + 6, (void FAR *)base);
    zd = 0;
    if ((count = collect_records(base, list)) != 0) {
        topk = 0;
        for (;;) {
            clear_regions();
            win_blank_line(2);
            win_print_new(nth_string(cur_site->lines + script_base, cur_op[5]), 3, 2);
            add_key_region(14, 15, 4, 10, 'x');
            win_blank_line(15);
            win_print_new(rec_exit, 14, 15);
            if (count > 9) {
                add_key_region(19, 15, 4, 11, 'm');
                win_print_new(rec_more, 19, 15);
            }
            win_print_new(rec_head, 3, 3);
            n = count - topk;
            n = n > 9 ? 9 : n;
            records_clear();
            for (ie = 0; ie != n; ie++) {
                recd = list[topk + ie] * 32 + base;
                sprintf(frame_line, rec_line_fmt, ie + 1, record_name(recd));
                win_print_new(frame_line, 0, ie + 4);
                win_print_new(recd + 0x13, 22, ie + 4);
                add_key_region(0, ie + 4, 38, ie, ie + '1');
            }
            if ((ie = wait_menu_event(1)) == -1)
                goto out;
            switch (ie) {
            case 10:
                goto out;
            case 11:
                topk += n;
                if (topk == count)
                    topk = 0;
                break;
            default:
edit:
                records_clear();
                win_blank_line(3);
                win_blank_line(15);
                clear_regions();
                win_print_new(rec_exit2, 14, 15);
                add_key_region(14, 15, 4, 10, 'x');
                if (cur_op[3]) {
                    win_print_new(rec_edit, 19, 15);
                    add_key_region(19, 15, 4, 11, 'e');
                }
                recd = list[topk + ie] * 32 + base;
                win_print_new(rec_label, 0, 6);
                win_print_new(recd, 6, 6);
                win_print_new(recd + 0x13, 6, 7);
                sprintf(frame_line, rec_info_fmt,
                        nth_string(*(i16 *)cur_op + script_base, 0),
                        nth_string(*(i16 *)cur_op + script_base, recd[0x1f] + 1));
                win_print_new(frame_line, 0, 8);
                if ((ck = wait_menu_event(1)) == -1)
                    goto out;
                if (ck == 11) {
                    if (input_line(frame_line, 6, 6, 18) == -1)
                        goto edit;
                    if (input_line(frame_line + 20, 6, 7, 9) == -1)
                        goto edit;
                    sprintf(recd, rec_fmt1, frame_line);
                    sprintf(recd + 0x13, rec_fmt2, frame_line + 20);
                    if (cur_site->pad0 == 9) {
                        if (strcmpi(rec_key1, frame_line) == 0
                            && strcmpi(rec_key2, frame_line + 20) == 0 && rec_flag)
                            rec_flag = 0;
                    } else if (cur_site->pad0 == 0x11) {
                        if (strcmpi(frame_line, alt_text) == 0
                            && strcmpi(frame_line + 20, rec_key3) == 0 && rec_state == -1)
                            rec_state = 0;
                    }
                }
                break;
            }
        }
    }
out:
    op = (unsigned char *)cur_op + 6;
    while (*op++ != 0)
        ;
    return op;
}

/* List the records in use; how many. */
int collect_records(char *rec, char *list)
{
    int n;
    int i;

    for (i = n = 0; *rec != 0; rec += 32, i++) {
        if (rec[0x1d] == 0xff)
            list[n++] = i;
        else
            list[n++] = i;
    }
    return n;
}

void records_clear(void)
{
    int i;

    for (i = 4; i != 15; i++)
        win_blank_line(i);
}

/* Read the messages the script lists, one at a time. */
void script_op5(unsigned char *op)
{
    int cntf;
    int k;
    unsigned char *sel;

    msg_base = (op[2] << 8) + op[1] + script_base;
    if ((cntf = collect_msgs(msg_base, msg_list)) == 0)
        return;
    msg_op = op;
    while ((k = choose(9, cntf, msg_line, msg_extra, 1, 4, 38)) != -1) {
        sel = msg_list[k] * 43 + msg_base;
        records_clear();
        win_blank_line(15);
        script_line(sel[7], 0, 15, 0);
        wait_release();
    }
}

/* List the messages that can be read now; how many. */
int collect_msgs(unsigned char *rec, char *list)
{
    unsigned char tj;
    int n;
    int i;

    for (i = n = 0; (tj = *rec) != 0; rec += 43, i++) {
        switch (tj) {
        case 0xff:
            list[n++] = i;
            break;
        case 0:
            if (msg_flag0)
                list[n++] = i;
            break;
        case 1:
            if (msg_flag1 == 2)
                list[n++] = i;
            break;
        case 2:
            if (msg_flag2)
                list[n++] = i;
            break;
        }
    }
    return n;
}

/* choose() callback: the page's frame. */
void msg_line(int shown, int count)
{
    run_script((msg_op[4] << 8) + msg_op[3]);
    clear_regions();
    add_key_region(14, 15, 4, 10, 'x');
    win_blank_line(15);
    win_print_new(msg_exit, 14, 15);
    if (count > shown) {
        add_key_region(19, 15, 4, 11, 'm');
        win_print_new(msg_more, 19, 15);
    }
    if (cur_site->pad0 == 4)
        win_print_new(msg_head1, 3, 2);
    else
        win_print_new(msg_head2, 3, 2);
}

/* choose() callback: one message's line. */
void msg_extra(int k, int y)
{
    unsigned char *m;

    m = msg_list[k] * 43 + msg_base;
    if (m[4]) {
        printf(msg_fatal);
        wait_release();
        quit_game();
    }
    sprintf(frame_line, msg_fmt1, record_name(m + 8));
    win_print_new(frame_line, 3, y);
    sprintf(frame_line, msg_fmt2, record_name(m + 0x11));
    win_print_new(frame_line, 12, y);
    if (cur_site->pad0 != 4) {
        sprintf(frame_line, msg_fmt3, record_name(m + 0x1e));
        win_print_new(frame_line, 25, y);
    }
}

/* Copy s to a static buffer, putting the player's name for code 1 and
 * today's date for code 2. */
char *record_name(char *s)
{
    char ca;
    char *d;

    d = expand_buf;
    while ((ca = *s) != 0) {
        switch (ca) {
        case 1:
            strcpy(d, alt_text);
            while (*d != 0)
                d++;
            s++;
            break;
        case 2:
            strcpy(d, date_string(clock_day));
            while (*d != 0)
                d++;
            s++;
            break;
        default:
            *d++ = *s++;
        }
    }
    *d++ = 0;
    return expand_buf;
}

/* Show count entries per to a page, through the two callbacks; the entry
 * picked, or -1. */
int choose(int per, int count, void (*frame)(), void (*line)(), int mode,
           int y0, int w)
{
    int topk;
    int ie;
    int n;

    topk = 0;
    for (;;) {
        (*frame)(per, count);
        n = (count - topk > per) ? per : count - topk;
        for (ie = 0; ie != n; ie++) {
            win_blank_line(ie + y0);
            sprintf(frame_line, num_fmt, ie + 1);
            win_print_new(frame_line, 0, ie + y0);
            add_key_region(0, ie + y0, w, ie, ie + '1');
            (*line)(ie + topk, ie + y0);
        }
        if ((ie = wait_menu_event(mode)) == -1)
            break;
        switch (ie) {
        case 10:
            goto out;
        case 11:
            topk += n;
            if (topk == count)
                topk = 0;
            break;
        default:
            return topk + ie;
        }
    }
out:
    return -1;
}

/* Spell out the site's password, cycling each letter into place. */
void show_password(void)
{
    char buf[2];
    int xc;
    char *pk;
    char ch;

    if (menu_lock) {
        win_wipe();
        win_print_new(pw_show_title, 11, 2);
        pk = cur_site->words + script_base;
        buf[1] = 0;
        for (xc = 11; *pk != 0; pk++, xc++) {
            for (ch = ' '; toupper(ch) != toupper(*pk); ch++) {
                buf[0] = toupper(ch);
                win_print_new(buf, xc, 4);
                delay(1);
            }
            buf[0] = *pk;
            win_print_new(buf, xc, 4);
        }
        target_picked = 1;
    }
}

/* Enter cyberspace and run it until the deck is unplugged. */
void jack_in(void)
{
    int i;

    busy = drain_timer != 0;
    player_dead = health == 0;
    cyber_gfx = cyber_images;
    no_tail = 1;
    cyber_setup(0);
    cyber_var1 = 0;
    cyber_var2 = 0;
    free_layer(4);
    in_cyber = 1;
    if (cyber_direct) {
        close_window();
        cyber_init();
        cyber_var3 = 1;
        cyber_draw();
        player_x = 0x1b0;
        player_y = 0x1d0;
        cyber_place();
        link_sel = 0x26;
        cyber_enter();
        goto start;
    } else {
        for (i = 0; i != 10; i++)
            if (site_room[i] == next_room)
                break;
        if (!mouse_centre) {
            cyber_x = site_xpos[i];
            player_x = pos_x[site_pos[i]];
            player_y = (pos_y[site_pos[i]] - 16) & 0x1ff;
        }
        close_window();
        cyber_init();
    }
    mouse_centre = 0;
    i = player_y;
    cyber_place();
    player_y = (player_y - 16) & 0x1ff;
    walk_dir = 0;
    for (cyber_steps = 4; cyber_steps != 0; cyber_steps--)
        cyber_step();
    player_y = i;
start:
    mouse_centre = 0;
    last_key = 0;
    for (;;) {
        start_delay(2);
        if (player_dead || cyber_direct || !busy) {
            if (cyber_direct)
                next_room = 0x31;
            if (player_dead)
                next_room = 3;
            link_mode = 0;
            in_cyber = -1;
            reset_world();
            no_tail = 0;
            return;
        }
        cyber_var4 = 0;
        cyber_draw();
        cyber_move();
        cyber_step();
        if (cyber_steps != 0)
            continue;
        last_key = 0;
        update_mouse();
        poll_input();
        switch (i = get_menu_event()) {
        case 0:
            reset_world();
            no_tail = 0;
            return;
        case 1:
            inv_use();
            break;
        case 2:
            cyber_key2();
            break;
        case 3:
            open_text(0);
            break;
        case 4:
            game_options();
            break;
        case 5:
            cyber_key5();
            break;
        }
        while (!delay_done())
            update_mouse();
        cyber_draw();
    }
    no_tail = 0;
}

/* Take one step: finish a move under way, or start one from the keys. */
void cyber_move(void)
{
    int ny;
    int nx;

    if (cyber_steps == 0) {
        walk_dir = -1;
        if (cyber_auto) {
            if (player_x != 0x70)
                walk_dir = 1;
            else
                walk_dir = 0;
            cyber_steps = 4;
        } else {
            read_walk_key();
            if (walk_dir != -1) {
                nx = dir_dx[walk_dir] * 4 + player_x;
                ny = dir_dy[walk_dir] * 4 + player_y;
                if (cyber_hold || cyber_auto)
                    cyber_steps = 4;
                else if ((nx & 0xff) == 0 || (ny & 0x7f) == 0) {
                    sound_event(4);
                    set_text_sel(0x17);
                } else
                    cyber_steps = 4;
            }
        }
    } else {
        player_x = (dir_dx[walk_dir] + player_x) & 0x1ff;
        player_y = (dir_dy[walk_dir] + player_y) & 0x1ff;
        cyber_steps--;
        cyber_place();
    }
}

/* Show the position and work out the zone. */
void cyber_place(void)
{
    char buf[4];

    sprintf(buf, pos_x_fmt, player_x);
    win_print_new(buf, 0x48, 0xb8);
    sprintf(buf, pos_y_fmt, player_y);
    win_print_new(buf, 0x68, 0xb8);
    sprintf(buf, zone_fmt, cyber_x = (player_x >= 0x100) + (player_y >> 7) * 2);
    win_print_new(buf, 0x28, 0xb8);
}

/* Load cyberspace's graphics and set up the deck's controls. */
void cyber_init(void)
{
    int i;

    load_anim(cyber_res1, (void FAR *)walk_images);
    show_layer(9);
    load_anim(cyber_res2, (void FAR *)&full_screen);
    load_bank(10);
    draw_hbar(0);
    draw_vbar(0);
    load_anim(cyber_res3, (void FAR *)&cyber_back);
    load_bank(9);
    show_layer(9);
    place_sprite(9, 0, 0, &cyber_back, 1);
    load_anim(cyber_res4, (void FAR *)&cyber_panel);
    load_bank(8);
    cyber_sprites[8] = cyber_sprites[4] = cyber_sprites[0] = (char FAR *)&cyber_panel;
    cyber_sprites[1] = walk_images;
    cyber_sprites[2] = cyber_img1;
    cyber_sprites[3] = cyber_img2;
    cyber_sprites[5] = cyber_img3;
    cyber_sprites[6] = cyber_img4;
    cyber_sprites[7] = cyber_img5;
    for (i = 3; i != 7; i++) {
        show_layer(i);
        place_sprite(i, 0, 0, (struct sprite FAR *)&ice_blank, 0);
    }
    show_layer(8);
    place_sprite(8, 0, 0x41, (struct sprite FAR *)cyber_sprites[0], 1);
    load_site_sprites();
    flush_cursor();
    show_layer(10);
    open_win(7, 0, 120, 320, 80, (char FAR *)&full_screen);
    clear_regions();
    add_full_region(0xa0, 0x7e, 0xb1, 0x8b, 1, 'i');
    add_full_region(0xb8, 0x7e, 0xc7, 0x8b, 2, 's');
    add_full_region(0xa0, 0x8d, 0xb1, 0x9b, 3, 'r');
    add_full_region(0xb8, 0x8d, 0xc7, 0x9b, 4, 'd');
    add_full_region(0xa0, 0x9d, 0xc7, 0xa7, 5, 'e');
    add_full_region(0xa0, 0xa9, 0xc7, 0xb2, 0, 'x');
    cyber_be63();
}

/* One frame of a move; on the last, move a square and enter any site. */
void cyber_step(void)
{
    char FAR *spr;

    if (cyber_steps != 0) {
        switch (walk_dir) {
        case 0:
            spr = cyber_sprites[cyber_steps + 3];
            break;
        case 1:
            spr = cyber_sprites[cyber_steps - 1];
            break;
        case 2:
            spr = cyber_sprites[9 - cyber_steps];
            break;
        case 3:
            spr = cyber_sprites[5 - cyber_steps];
            break;
        }
        if (!cyber_no_draw)
            draw_sprite(8, 0, 0, spr, 1);
        if (cyber_steps == 4) {
            grid_x = (unsigned)((player_x - 0x20) & 0x1ff) >> 4;
            grid_y = (unsigned)(player_y & 0x1ff) >> 4;
        }
        if (!cyber_no_draw)
            draw_grid(grid_x, grid_y);
        if (cyber_steps == 1) {
            switch (walk_dir) {
            case 0:
                grid_y = (grid_y + 1) & 0x1f;
                cyber_steps = 5;
                break;
            case 1:
                grid_x = (grid_x + 1) & 0x1f;
                cyber_steps = 5;
                break;
            case 2:
                grid_y = (grid_y - 1) & 0x1f;
                cyber_steps = 5;
                break;
            case 3:
                grid_x = (grid_x - 1) & 0x1f;
                cyber_steps = 5;
                break;
            }
            draw_grid(grid_x, grid_y);
            if ((link_sel = cyber_map[grid_y][(grid_x + 2) & 0x1f]) != -1) {
                if (!cyber_auto)
                    cyber_enter();
                else if (link_sel == 0x23)
                    cyber_enter();
            }
            draw_grid(grid_x, grid_y);
            cyber_steps = 1;
            link_sel = -1;
        }
    }
}

/* Draw the sites in the 5 by 3 window at gx, gy; blank the rest. */
void draw_grid(int gx, int gy)
{
    int dxb;
    int dya;
    int layer;

    if (!player_dead) {
        layer = 3;
        for (dya = 0; dya != 3; dya++)
            for (dxb = 0; dxb != 5; dxb++)
                if (cyber_map[(dya + gy) & 0x1f][(dxb + gx) & 0x1f] != -1 && layer != 7)
                    layer += draw_site(dxb, dya, layer);
        while (layer != 7) {
            draw_sprite(layer, 0, 0, (char FAR *)&ice_blank, 0);
            layer++;
        }
        flush_cursor();
    }
}

/* Draw the site at col, row of the window for this frame of the move,
 * on the given layer; whether it was on screen. */
int draw_site(int col, int row, int layer)
{
    int y;
    int idx;

    if (!(walk_dir & 1)) {
        if (walk_dir == 0)
            idx = row * 40 + col * 2 + cyber_steps * 10 - 10;
        else
            idx = row * 40 + (5 - cyber_steps) * 10 + col * 2 + 40;
        col = site_pos_fb[idx];
        y = site_pos_fb[idx + 1];
    } else {
        if (walk_dir == 1)
            idx = row * 60 + col * 2 + cyber_steps * 12 - 12;
        else
            idx = row * 60 + (5 - cyber_steps) * 12 + col * 2 + 2;
        col = site_pos_lr[idx];
        y = site_pos_lr[idx + 1];
    }
    if (y < 0)
        return 0;
    if (col - site_w[row] / 2 < 0)
        return 0;
    if (site_w[row] / 2 + col > 0x13f)
        return 0;
    draw_cursor(layer, col, y, site_sprites[row], 0);
    return 1;
}

/* Load the site sprites; the three sizes follow one another. */
void load_site_sprites(void)
{
    char *qh;
    int i;
    struct sprite *p;

    load_anim(site_res, (void FAR *)text_lines);
    for (i = 3; i != 7; i++)
        load_bank(i);
    p = (struct sprite *)text_lines;
    site_sprites[0] = (char FAR *)text_lines;
    qh = text_lines;
    qh += ((struct sprite *)text_lines)->w * ((struct sprite *)text_lines)->h + 8;
    site_sprites[1] = (char FAR *)(p = (struct sprite *)qh);
    qh += p->w * p->h + 8;
    site_sprites[2] = (char FAR *)(p = (struct sprite *)qh);
}

/* The horizontal gauge: n pixels in three colour bands. */
void draw_hbar(int n)
{
    int x;
    int part;

    fill_rect(n + 0xf0, 0x7e, 0x127, 0x87, 0);
    x = 0xf0;
    part = (n > 0x1c) ? 0x1c : n;
    fill_rect(0xf0, 0x7e, part + 0xf0, 0x87, 0xaa);
    x += part;
    if ((n -= part) != 0) {
        part = (n > 0xe) ? 0xe : n;
        fill_rect(x, 0x7e, part + x, 0x87, 0xee);
        x += part;
        if ((n -= part) != 0)
            fill_rect(x, 0x7e, n + x, 0x87, 0xcc);
    }
}

/* The vertical gauge, filling upwards. */
void draw_vbar(int n)
{
    int y;
    int part;

    fill_rect(0xd3, 0x84, 0xdb, 0xab - n, 0);
    y = 0xab;
    part = (n > 0x13) ? 0x13 : n;
    fill_rect(0xd3, 0xab - part, 0xdb, 0xab, 0xaa);
    y -= part;
    if ((n -= part) != 0) {
        part = (n > 0xa) ? 0xa : n;
        fill_rect(0xd3, y - part, 0xdb, y, 0xee);
        y -= part;
        if ((n -= part) != 0)
            fill_rect(0xd3, y - n, 0xdb, y, 0xcc);
    }
}

/* Fill a rectangle of the 4-bit screen buffer (two pixels a byte, 160
 * bytes a row) and show it. */
void fill_rect(int x0, int y0, int x1, int y1, int color)
{
    unsigned char FAR *pk;
    int yb;
    char k;
    int w;
    unsigned char cd;
    int skip;

    cd = color;
    pk = &screen_buf[y0 * 160 + (x0 >> 1)];
    w = (((x1 & 0xfffe) - (x0 & 0xfffe)) >> 1) + 1;
    skip = 160 - w;
    for (yb = y0; yb <= y1; yb++) {
        k = w;
        if (x0 & 1) {
            *pk++ = *pk & 0xf0 | cd & 0xf;
            if (--k == 0)
                continue;
        }
        while (--k)
            *pk++ = cd;
        if (x1 & 1)
            *pk++ = cd;
        else
            *pk++ = *pk & 0xf | cd & 0xf0;
        pk += skip;
    }
    show_rect_pic(x0, y0, x1, y1);
}

/* Meet the ICE at the current site: ask, fight it, and take the spoils. */
void cyber_enter(void)
{
    int res;
    int i;
    int py;
    int px;
    int steps;

    if (cyber_direct) {
        ice_setup();
        goto fight;
    } else {
        ice_flag = 0;
        steps = cyber_steps;
        px = player_x;
        py = player_y;
        cyber_move();
        cyber_steps = steps;
        player_x = px;
        player_y = py;
        sound_event(0);
        last_key = 0;
        if (!cyber_auto) {
            open_win(6, 12, 20, 21, 1, (char FAR *)0);
            win_print_new(ice_ask, 0, 0);
            add_key_region(16, 0, 1, 'y', 'y');
            add_key_region(18, 0, 1, 'n', 'n');
            last_key = wait_menu_event(0);
            close_win();
        }
        if (last_key == 'y' || cyber_auto) {
            ice_setup();
            ice_show();
            if (!(ice_id & 0x80) && ice_beaten[ice_id] == 0)
                set_text_sel(0x1c);
            res = ice_fight();
            ice_var = 0;
            ice_b591();
            if (res == 0) {
                ice_end(0);
                goto after;
            }
            {
                if (!(levels[5] & 0x80) && levels[5] < cyber_x)
                    levels[5] = cyber_x;
                if (!(ice_id & 0x80)) {
                    if (ice_beaten[ice_id] == 0) {
fight:
                        ice_end(1);
                        ice_ae8c();
                        cyber_var3 = 1;
                        cyber_draw();
                        if (ice_id != 9)
                            ice_count++;
                        if (ice_id == 11) {
                            if (!cyber_direct) {
                                cyber_direct++;
                                ice_say(ice_id * 4);
                                return;
                            } else
                                ice_say(0x34);
                        } else
                            ice_say(ice_id * 4);
                        res = ice_fight();
                        ice_var = 0;
                        if (ice_id == 11 && res) {
                            ice_final();
                            quit_game();
                        }
                        if (ice_flag == 0) {
                            health_drain = 0;
                            cyber_direct = 0;
                        } else {
                            ice_end(0);
                            relink();
                            goto after;
                        }
                        ice_say(ice_id * 4 + res + 1);
                        if (ice_id == 9) {
                            px = 0xff;
                            for (py = i = 9; i != 14; i++) {
                                if (i == 10)
                                    ;
                                else if (px > levels[i]) {
                                    px = levels[i];
                                    py = i;
                                }
                            }
                            levels[py] = -1;
                        }
                        if (res == 0) {
                            ice_end(0);
                            goto after;
                        }
                        ice_beaten[ice_id]++;
                        ice_end(1);
                        for (i = 0; i != 5; i++)
                            if (deck_has[i] && levels[i + 9] < 11)
                                levels[i + 9]++;
                    } else
                        ice_end(0);
                } else
                    ice_end(0);
                relink();
            }
        } else
            return;
after:
        if (!player_dead)
            ice_after();
    }
}

/* Run the fight until it is decided; whether the player won. */
int ice_fight(void)
{
    int k;

    cur_soft = -1;
    while (!ice_flag) {
        start_delay(2);
        if (cur_soft == 5)
            ice_48cd = 1;
        if (ice_48e9)
            ice_b555();
        if (ice_timer && --ice_timer == 0)
            ice_b3de();
        ice_tick++;
        if (!ice_48c6 && ice_tick == 0x80) {
            ice_48c6++;
            set_text_sel(0x18);
        }
        if (ice_48c8)
            ice_bc49();
        else {
            ice_b43e();
            ice_b346();
        }
        ice_b25e();
        ice_b2e2();
        ice_b591();
        cyber_draw();
        if (!ice_pause) {
            if (*cyber_gfx >= 0) {
                if (!busy && (ice_48c8 && ice_id != 11 || !ice_48c8))
                    *cyber_gfx = -1;
                else {
                    last_key = 0;
                    update_mouse();
                    poll_input();
                    switch (k = get_menu_event()) {
                    case -1:
                        break;
                    case 0:
                        if (!ice_48c8)
                            *cyber_gfx = -1;
                        break;
                    case 1:
                        inv_use();
                        break;
                    case 2:
                        cyber_key2();
                        break;
                    case 3:
                        open_text(0);
                        break;
                    case 4:
                        break;
                    case 5:
                        cyber_key5();
                        break;
                    }
                }
            }
            if (ice_state < 0)
                switch (*cyber_gfx) {
                case -1:
                    return 0;
                case -2:
                    ice_4bfc = 0;
                    return 1;
                case -3:
                    if (player_dead)
                        return 0;
                    player_dead = 1;
                    break;
                }
        }
        while (!delay_done())
            ;
        cyber_draw();
    }
    *cyber_gfx = -1;
    return 1;
}

/* Set up a fight with the current site's ICE. */
void ice_ae8c(void)
{
    int id;
    char *pm;
    char buf[32];

    health = health_max;
    ice_beb5();
    for (pm = ice_area; pm != ice_area + 0xf0; *pm++ = 0)
        ;
    for (id = 0; id != 6; id++)
        deck_has[id] = 0;
    ice_48c8 = 1;
    ice_48d4 = ice_state = -1;
    cyber_auto = 0;
    *cyber_gfx = 0;
    ice_48c6 = 1;
    ice_252b = 1;
    ice_252c = 1;
    cyber_var1 = *(i16 FAR *)(cyber_gfx + 8);
    cyber_var2 = 0x7ff;
    ice_id = cyber_gfx[10];
    ice_var = 0x80;
    load_resource(ice_res, (void FAR *)ice_data);
    sprintf(buf, ice_fmt, ice_id);
    load_anim(buf, (void FAR *)ice_spr);
    load_bank(6);
    draw_sprite(6, 0, 0, (char FAR *)ice_spr, 0);
    flush_cursor();
}

/* Back to cyberspace after a fight. */
void ice_after(void)
{
    show_layer(9);
    free_layer(5);
    free_layer(6);
    free_layer(7);
    flush_cursor();
    cyber_init();
}

/* Load the graphics for a fight. */
#define SPR(p) ((struct sprite FAR *)(p))

void ice_setup(void)
{
    int i;
    char FAR *s;

    for (i = 3; i != 7; i++)
        free_layer(i);
    flush_cursor();
    show_layer(8);
    load_anim(ice_res1, (void FAR *)&cyber_back);
    load_bank(9);
    show_layer(9);
    place_sprite(9, 0, 0, &cyber_back, 1);
    load_resource(ice_res2, (void FAR *)cyber_images);
    load_anim(ice_res3, (void FAR *)walk_images);
    load_bank(7);
    load_bank(5);
    for (i = 0, s = walk_images; i != 8; i++) {
        ice_frames[i] = (struct sprite FAR *)s;
        s += (unsigned)SPR(s)->w * SPR(s)->h + 8;
    }
    cyber_gfx = &cyber_images[link_sel * 44];
    cyber_var4 = 1;
    place_sprite(7, 0x68, 0x16, ice_frames[0], 0);
    place_sprite(6, 0xa0, 0x48, (struct sprite FAR *)site_sprites[0], 0);
    place_sprite(5, 0x68, 0x2a, ice_frames[1], 0);
    flush_cursor();
    load_anim(ice_res4, (void FAR *)ice_gfx);
    s = ice_gfx;
    ice_pics[0] = (struct sprite FAR *)ice_gfx;
    s += (unsigned)SPR(s)->w * SPR(s)->h + 8;
    ice_pics[1] = (struct sprite FAR *)s;
    for (i = 0; i != 5; i++) {
        ice_tab[i] = (struct sprite FAR *)s;
        s += (unsigned)SPR(s)->w * SPR(s)->h + 8;
    }
    load_bank(3);
    load_bank(4);
}

/* Reset the fight's state for the current site. */
void ice_show(void)
{
    int i;
    char *p;

    ice_252a = 1;
    ice_2529 = 0;
    ice_48c8 = 0;
    for (p = ice_area; p != ice_area + 0xf0; *p++ = 0)
        ;
    for (i = 0; i != 6; i++)
        deck_has[i] = 0;
    ice_48d4 = ice_state = -1;
    cyber_auto = 0;
    ice_252b = 1;
    ice_252c = 1;
    *cyber_gfx = 0;
    cyber_var1 = *(i16 FAR *)(cyber_gfx + 5);
    cyber_var2 = 0x7ff;
    ice_id = cyber_gfx[10];
    ice_var = 0x80;
}

void ice_end(int won)
{
    if (won)
        sound_event(9);
    draw_sprite(6, 0, 0, (char FAR *)&ice_blank, 0);
    free_layer(5);
    free_layer(7);
    flush_cursor();
}

void ice_b25e(void)
{
    if (*cyber_gfx < 0)
        return;
    if (!ice_48c6)
        return;
    if (ice_48c8 && !ice_count)
        return;
    if (ice_252c != 1)
        return;
    if (ice_state >= 0)
        return;
    ice_launch(ice_cb, 1);
    ice_b683(1, 0x82, ice_4a61);
}

void ice_cb(void)
{
    ice_48bf = ice_48c8 ? *(i16 FAR *)(cyber_gfx + 0x2a) : *(i16 FAR *)(cyber_gfx + 1);
    ice_b6cf();
}

void ice_b2e2(void)
{
    int i;

    ice_48d3++;
    for (i = 0; i != 2; i++)
        if (ice_slots[i] >= 0)
            switch (ice_slots[i]) {
            case 0:
                ice_b831(i);
                break;
            case 1:
                ice_b8c3(i);
                break;
            case 2:
                ice_b98e(i);
                break;
            }
}

/* Step the ICE's animation. */
void ice_b346(void)
{
    if (!ice_252a)
        return;
    if (ice_252d) {
        ice_252c = 0;
        if (--ice_252d != 0)
            return;
    } else if (--ice_252c != 0)
        return;
    ice_252c = ice_252b;
    if (!cyber_no_draw || (cyber_flip ^= 1) != 0) {
        draw_sprite(7, 0, 0, (char FAR *)ice_frames[ice_2529], 0);
        draw_sprite(5, 0, 0, (char FAR *)ice_frames[ice_2529 + 1], 0);
    } else
        return;
    ice_2529 = (ice_2529 + 2) & 7;
}

/* A program has run: does it hit? */
void ice_b3de(void)
{
    ice_pause = 0;
    if (ice_id != 11 && (unsigned char)rand() < ice_odds[cur_soft_level]) {
        *cyber_gfx = -1;
        sound_event(11);
        close_win();
    } else {
        win_print_new(ice_miss, 0, 1);
        sound_event(6);
        wait_release();
        close_win();
    }
}

void ice_b43e(void)
{
    int i;
    char FAR *s;

    if (*cyber_gfx < 0)
        return;
    if (ice_tick & 0x3f)
        return;
    if (!ice_48c7)
        return;
    if (ice_48c7 != -1) {
        if (--ice_48c7 == 0) {
            load_anim(ice_res5, (void FAR *)walk_images);
            load_bank(7);
            load_bank(5);
            for (i = 0, s = walk_images; i != 8; i++) {
                ice_frames[i] = (struct sprite FAR *)s;
                s += (unsigned)SPR(s)->w * SPR(s)->h + 8;
            }
            for (i = 0; i != 8; i += 2) {
                draw_sprite(7, 0, 0, (char FAR *)ice_frames[i], 0);
                draw_sprite(5, 0, 0, (char FAR *)ice_frames[i + 1], 0);
                flush_cursor();
                delay(2);
            }
        }
    }
    sound_event(5);
    ice_48bd = ice_48c3;
    ice_ba4c();
}

void ice_b555(void)
{
    if (--ice_48e9 == 0) {
        ice_pause = 0;
        close_win();
    } else {
        cyber_var2 += 0x22 << (ice_48eb - 1);
        if (cyber_var2 > 0x7ff) {
            cyber_var2 = 0x7ff;
            ice_48e9 = 1;
        }
        ice_bf2c();
    }
}

void ice_b591(void)
{
    flush_cursor();
}

/* Erase a program from the deck. */
void cyber_key5(void)
{
    char *p;

    if ((p = next_thing(1)) == 0)
        return;
    open_win(6, 7, 0x11, 0x18, 6, ice_win);
    win_print_new(ice_ask_t, 9, 0);
    sprintf(frame_line, ice_ask_f, item_name(p[0]), p[1]);
    win_print_new(frame_line, 2, 3);
    win_print_new(ice_ask_q, 1, 5);
    clear_regions();
    add_key_region(0xf, 5, 1, 'y', 'y');
    add_key_region(0x11, 5, 1, 'n', 'n');
    if (wait_menu_event(0) == 'y')
        *p = -1;
    close_win();
}

void cyber_key2(void)
{
    software_menu();
}

void ice_b683(int i, int a, char *b)
{
    ice_spd[i] = (a & 0x7f) * 3;
    ice_dir[i] = a & 0x80;
    ice_slots[i] = 0;
    ice_48da[i] = 0;
    ice_48dc[i] = 0;
    ice_ptr[i] = b;
    ice_48d3 = -1;
}

/* The ICE hits the player: shields first, then software and items. */
void ice_b6cf(void)
{
    char k;
    int left;
    unsigned vc;
    int i;
    char *p;

    sound_event(13);
    cyber_var3++;
    if ((vc = cyber_var2) == 0)
        goto soft;
    if ((cyber_var2 -= ice_48bf) >= 0)
        return;
    ice_48bf -= vc;
    cyber_var2 = 0;
soft:
    left = 0x1f;
    i = rand() & 0x1f;
again1:
    p = &deck_slots[i * 4];
    if (*p == -1)
        goto next1;
    vc = (rand() & 0xff) + p[2];
    if (vc >= 0x100)
        vc = 0xff;
    p[2] = vc;
    if (vc != 0)
        goto hit;
next1:
    i++;
    i &= 0x1f;
    if (--left != 0)
        goto again1;
    left = 0x1f;
    i = rand() & 0x1f;
again2:
    p = &items[i * 4];
    if (*p == 'S')
        goto take;
    if ((k = *p) < 0x1d || k > 0x34)
        goto next2;
take:
    vc = (rand() & 0xff) + p[2];
    if (vc >= 0x80)
        vc = 0x7f;
    p[2] = vc;
    if (vc != 0)
        goto hit;
next2:
    i = (i + 1) & 0x1f;
    if (--left != 0)
        goto again2;
hit:
    ice_48bf >>= 1;
    health -= ice_48bf;
    if (health > 0)
        goto alive;
    health = 0;
    *cyber_gfx = -3;
    sound_event(7);
    goto done;
alive:
    if (ice_48cc)
        goto done;
    if (health > 0x400)
        goto done;
    set_text_sel(0x1d);
    ice_48cc++;
done:
    ice_beb5();
}

/* Slot animation 0: pop up at the slot's position. */
void ice_b831(int i)
{
    struct pt *pt;
    int f;

    if (ice_48d3 & 3)
        return;
    pt = (struct pt *)ice_ptr[i];
    f = ice_48da[i]++;
    if (f == 1) {
        ice_48da[i] = 0;
        ice_slots[i]++;
    }
    if (f == 0)
        place_sprite(i + 3, pt->x, pt->y, ice_pics[f], 0);
    else
        draw_sprite(i + 3, 0, 0, (char FAR *)ice_pics[f], 0);
}

/* Slot animation 1: follow the slot's path. */
void ice_b8c3(int i)
{
    int frame;
    int step;
    struct pt *pth;
    char *pic;

    if (i != 0) {
        if (!ice_48c8 && ice_252b != ++ice_2592)
            return;
        ice_2592 = 0;
    }
    step = ice_48dc[i]++;
    pth = (struct pt *)ice_ptr[i] + step;
    if (*cyber_gfx < 0 || pth->x == -1) {
        ice_48da[i] = 0;
        ice_slots[i]++;
        return;
    }
    frame = ice_48da[i]++;
    if (frame == 1)
        ice_48da[i] = 0;
    pic = pth->y > 0x5a ? ice_hi : ice_lo;
    draw_cursor(i + 3, pth->x, pth->y, ice_pics[frame], 0);
}

/* Slot animation 2: the hit, then the slot's callback. */
void ice_b98e(int i)
{
    int f;
    char *pic;

    if (ice_48d3 & 1)
        return;
    f = ice_48da[i]++;
    if (f == 4) {
        ice_slots[i] = -1;
        free_layer(i + 3);
        ice_b591();
        if (*cyber_gfx >= 0)
            (*ice_fn[i])();
        else if (ice_pause) {
            ice_48c7 = 0;
            ice_pause = 0;
            ice_48e9 = 0;
            if (!ice_48c8)
                close_win();
        }
    } else {
        pic = ice_dir[i] ? ice_left : ice_right;
        draw_sprite(i + 3, 0, 0, (char FAR *)ice_tab[f], 0);
    }
}

void ice_launch(void (*fn)(), int i)
{
    ice_fn[i] = fn;
}

/* A program hits the ICE. */
void ice_ba4c(void)
{
    sound_event(5);
    ice_48c9++;
    if (cyber_var1 - ice_48bd < -20) {
        *cyber_gfx = -2;
        ice_bac8();
    } else {
        cyber_var3++;
        cyber_var1 -= ice_48bd;
        ice_48bd = 0;
        if (cyber_var1 < 0) {
            cyber_var1 = 0;
            if (ice_48cb) {
                if (*cyber_gfx < 0)
                    return;
                else {
                    *cyber_gfx = -2;
                    ice_bac8();
                    return;
                }
            } else {
                set_text_sel(0x19);
                ice_48cb++;
            }
        }
    }
}

/* The ICE breaks up. */
void ice_bac8(void)
{
    char FAR *sp;
    int i;

    sound_event(9);
    for (i = 0; i != 8; i++) {
        ice_bb5d(ice_2529, ice_mask[i]);
        draw_sprite(7, 0, 0, (char FAR *)ice_frames[ice_2529], 0);
        draw_sprite(5, 0, 0, (char FAR *)ice_frames[ice_2529 + 1], 0);
        flush_cursor();
        delay(2);
    }
    ice_252a = 0;
}

/* Mask the pixels of a frame pair. */
void ice_bb5d(int f, unsigned char mask)
{
    int kc;
    int n;
    int half;
    char FAR *dst;
    struct sprite FAR *spr;

    for (half = 0; half != 2; half++) {
        spr = ice_frames[f++];
        dst = (char FAR *)spr + 8;
        n = spr->w * spr->h;
        for (kc = 0; kc != n; kc++)
            *dst++ &= mask;
    }
}

/* Show message n of the fight's text block in the centre of the screen. */
void ice_say(int n)
{
    int old;
    int i;
    int oy;
    int ox;
    char *p;

    p = ice_data;
    for (i = 0; i != n; i++)
        while (*p++ != 0)
            ;
    ox = player_x;
    oy = player_y;
    i = no_tail;
    no_tail = 0;
    old = ice_25b4;
    ice_25b4 = -1;
    player_x = 0xa0;
    player_y = 0x50;
    message_wait(p);
    no_tail = i;
    ice_25b4 = old;
    player_x = ox;
    player_y = oy;
}

/* Run the program picked during the fight. */
void ice_bc49(void)
{
    if (cur_soft == -1)
        return;
    ice_soft = cur_soft;
    cur_soft = -1;
    switch (ice_soft) {
    case 6:
        ice_pause = 0x1f;
        ice_timer = 0x1f;
        open_win(6, 9, 0x11, 0x11, 5, (char FAR *)0);
        win_print_new(ice_6_msg, 0, 1);
        break;
    case 10:
        ice_launch(ice_c116, 0);
        ice_path[38].x = 0xa0;
        ice_path[41].x = 0xa0;
        ice_pause = 1;
        ice_b683(0, 1, (char *)ice_path);
        break;
    case 14:
        if (cur_soft_level + 1 == ice_4bfc)
            sound_event(6);
        else {
            ice_4bfc++;
            health = health_max;
            ice_beb5();
            sound_event(11);
        }
        break;
    case 15:
        sound_event(1);
        break;
    default:
        if (ice_soft < 9) {
            sound_event(6);
            break;
        }
        if (soft_uses[ice_soft] > 4) {
            sound_event(6);
            break;
        }
        ice_launch(ice_bd96, 0);
        ice_path[38].x = -1;
        ice_pause = -1;
        ice_b683(0, 0x80, (char *)ice_path);
    }
}

/* An attack program reaches the ICE. */
void ice_bd96(void)
{
    int dmg;
    int i;

    ice_pause = 0;
    if (!ice_48ce) {
        if (cyber_gfx[7] == ice_soft) {
            ice_48ce++;
            sound_event(13);
            ice_say((ice_id << 2) | 3);
        } else
            goto miss;
    } else
        sound_event(5);
    dmg = 8;
    for (i = 0; i != cur_soft_level; i++)
        dmg <<= 1;
    dmg /= ++soft_uses[ice_soft];
    if ((cyber_var1 -= dmg) < 0) {
        *cyber_gfx = -2;
        cyber_var1 = 0;
    }
    cyber_var3 = 1;
hint:
    if (!ice_count) {
        ice_count++;
        ice_say(0x30);
    }
    return;
miss:
    sound_event(5);
    goto hint;
}

void cyber_be63(void)
{
    int i;

    ice_a640 = 0xe8;
    for (i = 0; i != 8; i++) {
        ice_pts[i].x = 0xe8;
        ice_pts[i].y = 0xa7;
        ice_pts[i].v = ice_c0d6(0xe8, 0xa7);
    }
    ice_bebd();
}

void ice_beb5(void)
{
    ice_8cde = 1;
}

/* Pick the fight music for the player's health. */
void ice_bebd(void)
{
    char *w;

    if (health > 1500)
        ice_lvl = 3;
    else if (health > 1000)
        ice_lvl = 2;
    else if (health > 500)
        ice_lvl = 1;
    else
        ice_lvl = 0;
    ice_lvl = 3 - ice_lvl;
    if ((w = ice_tunes[ice_lvl]) != ice_tune)
        ice_tune = ice_note = w;
    ice_lvl = ice_lvls[ice_lvl];
    ice_8cde = 0;
}

/* Redraw the shield bar. */
void ice_bf2c(void)
{
    i32 unused;
    i32 l;

    l = (u32)(0x7ff - cyber_var2) * 0x27 / 0x7ff;
    ((void (*)())draw_vbar)(l);   /* unprototyped in the original's source */
}

/* Redraw the ICE's strength bar. */
void ice_bf63(void)
{
    i32 maxd;
    i32 cur;

    maxd = ice_48c8 ? *(u16 FAR *)(cyber_gfx + 8) : *(u16 FAR *)(cyber_gfx + 5);
    cur = (unsigned)cyber_var1;
    maxd = (maxd - cur) * 0x37 / maxd;
    ((void (*)())draw_hbar)(maxd);
}

/* One frame of the fight display: bars and the scrolling trace. */
void cyber_draw(void)
{
    if (cyber_var3) {
        ice_bf2c();
        ice_bf63();
        cyber_var3 = 0;
    }
    ice_c07a(ice_pts[7].x, ice_pts[7].y, ice_pts[7].v);
    memmove(&ice_pts[1], &ice_pts[0], 0x2a);
    if ((ice_pts[0].x = *ice_note) == -1) {
        ice_a640 += ice_note[-2] + 1;
        if (ice_8cde)
            ice_bebd();
        ice_note = ice_tune;
        ice_pts[0].x = *ice_note;
    }
    ice_pts[0].x += ice_a640;
    ice_pts[0].y = ice_note[1] + 0xa7;
    ice_pts[0].v = ice_c0d6(ice_pts[0].x, ice_pts[0].y);
    ice_c07a(ice_pts[0].x, ice_pts[0].y, ice_lvl);
    if (ice_pts[0].x > 0x128)
        ice_a640 = 0xe8;
    ice_note += 2;
}

/* Set the trace pixel at (x, y) to colour c. */
void ice_c07a(int x, int y, char c)
{
    int p;
    char m;

    p = y * 160 + (x >> 1) - 19200;
    m = x & 1 ? 0x0f : 0xf0;
    c &= m;
    cyber_pix[p] = cyber_pix[p] & ~m | c;
    show_rect_pic(x, y, x, y);
}

/* The trace pixel at (x, y). */
int ice_c0d6(int x, int y)
{
    int p;
    char m;

    p = y * 160 + (x >> 1) - 19200;
    m = x & 1 ? 0x0f : 0xf0;
    return (char)cyber_pix[p] & m;
}

/* A virus program reaches the ICE. */
void ice_c116(void)
{
    ice_pause = 0;
    open_win(6, 9, 0x11, 0x11, 5, (char FAR *)0);
    show_thing(0x4d, 0, 0, 1, 0);
    win_print_new(ice_c116_t, 0, 2);
    if ((unsigned char)rand() < ice_odds2[cur_soft_level] && cyber_gfx[7] >= 0) {
        show_thing(cyber_gfx[7] + 0x43, 0, 0, 0, 3);
        wait_release();
        close_win();
    } else {
        win_print_new(ice_c116_f, 0, 3);
        wait_release();
        close_win();
        return;
    }
}

/* The end of the game. */
void ice_final(void)
{
    char *p;
    int i;

    cyber_setup(-1);
    load_resource(ice_res6, (void FAR *)ice_data);
    for (i = 0; i != 8; i++)
        ice_say(i);
    ice_end(1);
    for (i = 0; i != 11; i++)
        show_layer(i);
    load_anim(ice_res7, (void FAR *)&full_screen);
    sound_event(14);
    load_bank(10);
    open_win(7, 0, 0, 0x140, 0xc8, (char FAR *)&full_screen);
    open_win(6, 1, 0x14, 0x26, 4, (char FAR *)0);
    p = ice_data;
    for (i = 0; i != 8; i++)
        while (*p++ != 0)
            ;
    win_print_at(p, 0, 3);
    wait_release();
    quit_game();
}
