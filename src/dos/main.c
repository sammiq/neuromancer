/* cflags: /Zi */
/* Start-up and the main loop: CS:0010-03E7.
 * Names are provisional; the odd local names give the original frame
 * layout (MSC 5.0 orders locals by a hash of their names).  Text is the
 * game's own, referred to by address. */

struct sprite {
    int x, y;
    int w, h;
};

extern void open_win(int, int, int, int, int, char far *);
extern void close_win(void);
extern void win_wipe(void);
extern void win_print_new(char *, int, int);
extern void add_key_region(int, int, int, int, int);
extern int wait_menu_event(int);
extern int input_line(char *, int, int, int);
extern void open_window();
extern void far sound_event(int);
extern void far sound_init(void);
extern void load_anim(char *, void far *);
extern void load_resource(char *, void far *);
extern void load_bank(int);
extern void place_sprite(int, int, int, struct sprite far *, int);
extern void flush_cursor(void);
extern void delay(int);
extern void cyber_setup(int);
extern void stub_cd80(void);
extern void update_timers(void);
extern void poll_input(void);
extern void read_walk_key(void);
extern void walk_update(void);
extern int get_key_event(void);
extern void load_walk(void);
extern void reset_rooms(void);
extern void go_room(int);
extern void jack_in(void);
extern void text_menu(void);
extern void inventory_menu(void);
extern void options_menu(void);
extern void software_menu(void);
extern void open_text(int);
extern void game_options(void);
extern char *strcpy(char *, char *);
extern int setjmp(int *);

extern void init_tables(void);
extern void load_file(char *, void far *);
extern void setup_screen(void);
extern void video_init(void);
extern void layers_init(void);
extern void set_palette(int);
extern void new_game(void);
extern void load_menu(void);
extern void enter_cmd(int);
extern int room_event();

extern unsigned char xlat_tbl[];
extern int mouse_present;
extern int video_mode;
extern int cyber_no_draw;
extern int scroll_speed;
extern char *drv_names[];
extern void (far *gfx_init)();
extern char far *text_font;
extern char far *wide_font;
extern char far drv_blob;
extern struct sprite far cursor_sprite;
extern struct sprite far full_screen;
extern char far think_tail_left[];
extern char frame_corner[];
extern char alt_text[];
extern int restart_jb[];
extern int cyber_jb[];
extern char in_cyber;
extern char cyber_direct;
extern char text_sel;
extern int walk_locked;
extern char cfg_name[];
extern char res_cursor[];
extern char res_screen[];
extern char res_tails[];
extern char res_frame[];
extern char msg_new[];
extern char msg_name[];

int main_loop(void);

int main(int argc, char **argv)
{
    int i;
    int k;
    long drv;
    char buf[20];

    for (i = 0x15ff; i >= 0; i--)
        xlat_tbl[i] = i;
    init_tables();
    if (argc != 1)
        setup_screen();
    else {
        load_file(cfg_name, (void far *)&mouse_present);
        if (video_mode == -1)
            setup_screen();
    }
    scroll_speed = cyber_no_draw == 0 ? 2 : 8;
    video_init();
    drv = (long)(char far *)&drv_blob;
    drv = (drv + 0x10000L) & 0xffff0000L;
    load_file(drv_names[video_mode], (void far *)drv);
    gfx_init = (void (far *)())drv;
    text_font = (char far *)(drv + 3);
    wide_font = (char far *)(drv + 6);
    (*gfx_init)();
    layers_init();
    sound_init();
    if (mouse_present)
        set_palette(mouse_present - 1);
    load_anim(res_cursor, (void far *)&cursor_sprite);
    load_bank(0);
    if (mouse_present)
        place_sprite(0, 0xa0, 0x64, &cursor_sprite, 0);
    load_anim(res_screen, (void far *)&full_screen);
    load_bank(10);
    place_sprite(10, 0, 0, &full_screen, 1);
    flush_cursor();
    cyber_setup(-1);
    stub_cd80();
    load_anim(res_tails, (void far *)think_tail_left);
    load_bank(3);
    load_resource(res_frame, (void far *)frame_corner);
    load_walk();
    delay(10);
again:
    open_win(6, 5, 0x14, 0xa, 1, (char far *)0);
    win_print_new(msg_new, 1, 0);
    add_key_region(1, 0, 3, 0, 0x6e);
    add_key_region(5, 0, 4, 1, 0x6c);
    sound_event(1);
    k = wait_menu_event(0);
    close_win();
    if (k == 0) {
        open_win(6, 5, 0x14, 0xe, 3, (char far *)0);
        win_print_new(msg_name, 0, 0);
        if (input_line(buf, 0, 2, 10) == 0 && buf[0])
            strcpy(alt_text, buf);
        close_win();
        open_window(0);
        new_game();
    }
    if (setjmp(restart_jb)) {
        load_walk();
        reset_rooms();
        go_room(0);
    } else if (setjmp(cyber_jb))
        jack_in();
    if (k) {
        k = 0;
        open_win(6, 7, 0x10, 0x10, 6, (char far *)0);
        win_wipe();
        load_menu();
        close_win();
        goto again;
    }
    cyber_setup(0);
    for (;;)
        switch (i = main_loop()) {
        case 0:
            inventory_menu();
            break;
        case 1:
            in_cyber = 0;
            options_menu();
            break;
        case 2:
            enter_cmd(1);
            break;
        case 3:
            software_menu();
            break;
        case 4:
            open_text(0);
            break;
        case 5:
            game_options();
            break;
        case 10:
            cyber_setup(3);
            break;
        case 11:
            cyber_setup(2);
            break;
        case 12:
            cyber_setup(0);
            break;
        case 13:
            cyber_setup(1);
            break;
        }
}

/* Run the world until the player picks a command. */
int main_loop(void)
{
    int k;

    for (;;) {
        poll_input();
        room_event(6);
        room_event(2);
        flush_cursor();
        update_timers();
        if (cyber_direct == 4) {
            text_sel = 0x1b;
            text_menu();
            jack_in();
            continue;
        }
        if (!walk_locked) {
            read_walk_key();
            walk_update();
            if ((k = get_key_event()) != -1)
                return k;
        }
    }
}
