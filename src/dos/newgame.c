/* cflags: /Zi */
/* Starting play: CS:03E8-047F.  Names are provisional; text is the game's
 * own, referred to by address. */

struct sprite {
    int x, y;
    int w, h;
};

extern void load_anim(char *, void far *);
extern void load_bank(int);
extern void show_layer(int);
extern void place_sprite(int, int, int, struct sprite far *, int);
extern void flush_cursor(void);
extern void cyber_setup(int);
extern void go_room(int);
extern void jack_in(void);

extern int no_tail;
extern struct sprite far full_screen;
extern struct sprite far room_frame;
extern char res_room_screen[];

void reset_rooms(void);

void new_game(void)
{
    if (!no_tail) {
        reset_rooms();
        go_room(0);
    } else
        jack_in();
}

/* Put up the screen for walking about. */
void reset_rooms(void)
{
    load_anim(res_room_screen, (void far *)&full_screen);
    load_bank(10);
    show_layer(10);
    place_sprite(10, 0, 0, &full_screen, 1);
    show_layer(9);
    place_sprite(9, 8, 8, &room_frame, 1);
    flush_cursor();
    cyber_setup(0);
}
