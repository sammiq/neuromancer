/* cflags: /Os /Zi */
/* Start-up checks, loading resources, the room picture and its
 * animations, saving and loading games, asking for disks: CS:24F8-3042.
 * (Built with /Os, so functions without arguments or locals have no stack
 * frame.)  Names are provisional; text is the game's own, referred to by
 * address. */

extern int res_handle;
extern unsigned char nib_idx0[];
extern char far win_default_buf[];
extern int far room_state[];
extern int far anim_data[];
extern char room_buf;
extern int missing_files, cur_drive;
extern char res_file1[], res_file2[];
extern unsigned _dos_open(char *, unsigned, int *);
extern void _dos_getdrive(unsigned *);
extern void hook_int24(void);

extern int sprintf();
extern char *strstr(char *, char *);
extern int res_open(char *);
extern int file_read(int, char far *, int);
extern void far unpack_init(void);
extern int far unpack_file(void far *, long);
extern unsigned _dos_close(int);
extern int find_resource(char *);
extern void load_bank(int);
extern void draw_sprite(int, int, int, char far *, int);
extern void flush_cursor(void);
extern void anim_start(int);

extern char res_name_a[], res_name_b[];
extern char fmt_room_res[], fmt_pic_res[], fmt_anim_res[];

void room_pic(int);
int unpack_pic(char far *, char far *, int);

struct resource {
    char name[14];
    long offset;
    long size;
};
extern struct resource *cur_res;
extern int res_error;
extern void carry_nibble(char far **);
extern void far_memcpy(char far *, char far *, int);
extern void file_write(int, void far *, unsigned);
extern int paused;
extern void open_win(int, int, int, int, int, char far *);
extern void close_win(void);
extern void win_print_new(char *, int, int);
extern void win_wipe(void);
extern void clear_regions(void);
extern void add_key_region(int, int, int, int, int);
extern int wait_menu_event(int);
extern unsigned char wait_release(void);
extern void quit_game(void);
void load_menu(void);
void save_menu(void);
extern void slot_save(int);
extern void slot_load(int);
extern int health_drain;
struct obj;
extern char room_objs[], item_names[], link_state[], save_end[];
extern char visited[], save_area[], save_area_end[];
extern char far text_head;
extern char panel_flag;
extern int mouse_present, no_tail;
extern char mouse_centre;
extern char far cursor_sprite[];
extern char restart_jb[], cyber_jb[];
extern void file_skip(int, long);
extern void save_windows(int), load_windows(int);
extern void save_panels(int), load_panels(int);
extern void show_layer(int);
extern void place_sprite();
extern void longjmp(char *, int);
extern void far sound_stop(void);
extern void set_video_mode(int);
extern void restore_int1b(void);
extern void unhook_int24(void);
extern void exit(int);
extern char save_name[], load_name[], msg_save_err[];
struct diskinfo {
    unsigned drive, head, track, sector, nsectors;
    void far *buffer;
};
extern struct diskinfo disk_req;
extern unsigned _bios_disk(unsigned, struct diskinfo *);
extern int show_message();
extern char far panel_buf[];
extern char fmt_no_res[], fmt_path1[], fmt_path2[];
extern char msg_disk0[], msg_disk1[], msg_disk2[], msg_disk3[];
int disk_ok(void);
void ask_disk(int);
extern char msg_save0[], msg_save1[], msg_save2[];
extern char msg_load0[], msg_load1[], msg_load2[];
extern char msg_opt0[], msg_opt1[], msg_opt2[], msg_opt3[], msg_opt4[];
extern char msg_opt5[], msg_opt6[], msg_opt7[], msg_opt8[], msg_opt9[];

/* Count which of the two data files are missing and note the drive. */
void init_tables(void)
{
    if (_dos_open(res_file1, 0, &res_handle) != 0)
        missing_files++;
    _dos_close(res_handle);
    if (_dos_open(res_file2, 0, &res_handle) != 0)
        missing_files++;
    _dos_close(res_handle);
    _dos_getdrive((unsigned *)&cur_drive);
    cur_drive--;
    hook_int24();
}

/* Load the named resource into dst, unpacking it; returns its size. */
int load_resource(char *name, void far *dst)
{
    int n;

    res_open(name);
    if (strstr(name, res_name_a) || strstr(name, res_name_b))
        file_read(res_handle, (char far *)nib_idx0, 0x20);
    unpack_init();
    n = unpack_file(dst, 0xffffL);
    _dos_close(res_handle);
    return n;
}

/* Load room n's script block and picture. */
void room_init(int n)
{
    char name[16];

    sprintf(name, fmt_room_res, n + 1);
    load_resource(name, (char far *)&room_buf);
    room_pic(n);
}

/* Load room n's picture, show it, and start its animations if it has
   any. */
void room_pic(int n)
{
    int far *q;
    char name[10];
    long pad;           /* unused */
    int cnt;

    if (n == 0x1b)
        n = 9;
    n++;
    sprintf(name, fmt_pic_res, n);
    load_resource(name, win_default_buf);
    load_bank(9);
    unpack_pic((char far *)room_state, win_default_buf, 0x4280);
    q = &room_state[76];
    cnt = 0x20f4;
    do {
        *q ^= q[-76];
        q++;
    } while (--cnt);
    ((void (*)())draw_sprite)(9, 0, 0, 0, 0);
    flush_cursor();
    sprintf(name, fmt_anim_res, n);
    anim_start(!find_resource(name) ? -1 : (load_resource(name, anim_data), 0));
}

/* Load an animation: a chain of frames, each an 8-byte header and packed
   pictures.  Every frame after the first is stored as the XOR of each row
   with the row above it. */
void load_anim(char *name, char far *dst)
{
    int na;
    char bufb[80];      /* unused */
    int len;
    char far *next;
    char far *src;
    int w;

    na = load_resource(name, win_default_buf);
    carry_nibble(&dst);
    src = win_default_buf;
    carry_nibble(&src);
    src[na + 4] = 0;
    src[na + 5] = 0;
    while (carry_nibble(&src), w = ((int far *)src)[2],
           (len = ((int far *)src)[3] * w) != 0) {
        next = src + unpack_pic(dst + 8, src + 8, len) + 8;
        far_memcpy(dst, src, 8);
        src = dst + 8;
        dst += len + 8;
        len -= w;
        while (len != 0) {
            src[w] ^= *src;
            src++;
            len--;
        }
        src = next;
    }
    _dos_close(res_handle);
}

/* Read the whole of the resource name into dst. */
void load_file(char *name, char far *dst)
{
    long doneg;
    register int n;

    doneg = 0;
    res_open(name);
    while (cur_res->size != doneg) {
        n = cur_res->size - doneg;
        n = n > 0x2000 ? 0x2000 : n;
        file_read(res_handle, dst, n);
        dst += n;
        doneg += n;
    }
    _dos_close(res_handle);
}

/* Write n bytes from src over the resource name. */
int save_file(char *name, char far *src, int n)
{
    res_open(name);
    file_write(res_handle, src, n);
    _dos_close(res_handle);
    return res_error;
}

/* Unpack n bytes of run-length data from src to dst; returns the number
   of packed bytes used. */
int unpack_pic(char far *dst, char far *src, int n)
{
    char op;
    register int kd;
    char cl;
    char far *start;

    start = src;
    while (n != 0) {
        if ((op = *src) >= 0 && op <= 0x7f) {
            kd = *src++ + 1;
            cl = *src++;
            n -= kd;
            while (kd--)
                *dst++ = cl;
        } else {
            kd = -*src++;
            n -= kd;
            while (kd--)
                *dst++ = *src++;
        }
    }
    return src - start;
}

int far read_chunk(char far *dst, int n)
{
    carry_nibble(&dst);
    return file_read(res_handle, dst, n);
}

/* The options window. */
void game_options(void)
{
    int k;

    open_win(6, 7, 16, 16, 6, (char far *)0);
    for (;;) {
        win_print_new(msg_opt0, 2, 0);
        win_print_new(msg_opt1, 0, 1);
        win_print_new(msg_opt2, 0, 2);
        win_print_new(msg_opt3, 0, 3);
        win_print_new(msg_opt4, 0, 4);
        win_print_new(msg_opt5, 6, 5);
        clear_regions();
        add_key_region(0, 1, 16, 1, 'l');
        add_key_region(0, 2, 16, 2, 's');
        add_key_region(0, 3, 16, 3, 'p');
        add_key_region(0, 4, 16, 4, 'q');
        add_key_region(6, 5, 4, 10, 'x');
        k = wait_menu_event(0);
        win_wipe();
        switch (k) {
        case 1:
            load_menu();
            break;
        case 2:
            save_menu();
            break;
        case 3:
            win_print_new(msg_opt6, 0, 2);
            win_print_new(msg_opt7, 0, 4);
            paused = 1;
            wait_release();
            paused = 0;
            break;
        case 4:
            win_print_new(msg_opt8, 6, 0);
            win_print_new(msg_opt9, 0, 3);
            clear_regions();
            add_key_region(11, 3, 1, 1, 'y');
            add_key_region(13, 3, 1, 0, 'n');
            if (wait_menu_event(0) != 0)
                quit_game();
            break;
        case 10:
            close_win();
            return;
        }
        win_wipe();
    }
}

/* Pick a slot to save the game in. */
void save_menu(void)
{
    int saved;
    int k;

    saved = health_drain;
    health_drain = 0;
    clear_regions();
    win_print_new(msg_save0, 4, 0);
    win_print_new(msg_save1, 3, 2);
    win_print_new(msg_save2, 6, 5);
    for (k = 0; k != 4; k++)
        add_key_region(3 * k + 3, 2, 1, k, k + '1');
    add_key_region(6, 5, 4, 10, 'x');
    if ((k = wait_menu_event(0)) == 10)
        health_drain = saved;
    else {
        health_drain = saved;
        slot_save(k);
    }
}

/* Pick a slot to load a game from. */
void load_menu(void)
{
    int saved;
    int k;

    saved = health_drain;
    health_drain = 0;
    clear_regions();
    win_print_new(msg_load0, 4, 0);
    win_print_new(msg_load1, 3, 2);
    win_print_new(msg_load2, 6, 5);
    for (k = 0; k != 4; k++)
        add_key_region(3 * k + 3, 2, 1, k, k + '1');
    add_key_region(6, 5, 4, 10, 'x');
    if ((k = wait_menu_event(0)) == 10)
        health_drain = saved;
    else
        slot_load(k);
}

/* Write the game to save slot n. */
void slot_save(int n)
{
    int unused;

    res_open(save_name);
    file_skip(res_handle, n * 3000L);
    file_write(res_handle, (char far *)room_objs, item_names - room_objs);
    file_write(res_handle, (char far *)link_state, save_end - link_state);
    file_write(res_handle, (char far *)visited, 8);
    file_write(res_handle, (char far *)save_area, save_area_end - save_area);
    save_windows(res_handle);
    save_panels(res_handle);
    _dos_close(res_handle);
    if (res_error) {
        win_wipe();
        win_print_new(msg_save_err, 0, 0);
        wait_release();
    }
}

/* Read the game from save slot n and restart play from it. */
void slot_load(int n)
{
    char unused[86];

    close_win();
    res_open(load_name);
    file_skip(res_handle, n * 3000L);
    file_read(res_handle, (char far *)room_objs, item_names - room_objs);
    file_read(res_handle, (char far *)link_state, save_end - link_state);
    file_read(res_handle, (char far *)visited, 8);
    file_read(res_handle, (char far *)save_area, save_area_end - save_area);
    load_windows(res_handle);
    load_panels(res_handle);
    _dos_close(res_handle);
    if (mouse_present) {
        show_layer(0);
        place_sprite(0, 0xa0, 0x64, cursor_sprite, 0);
    } else
        show_layer(0);
    close_win();
    text_head = -1;
    panel_flag = 0;
    mouse_centre = 1;
    if (no_tail)
        longjmp(cyber_jb, 21);
    else {
        show_layer(4);
        longjmp(restart_jb, 21);
    }
}

void quit_game(void)
{
    sound_stop();
    set_video_mode(3);
    restore_int1b();
    unhook_int24();
    exit(0);
}

/* Open the data file holding the resource name, asking for the right
   disk if need be, and seek to the resource. */
int res_open(char *name)
{
    int n;
    char path[80];

    res_error = 0;
    if ((n = find_resource(name)) == 0) {
        show_message(fmt_no_res, name);
        quit_game();
    }
again:
    sprintf(path, fmt_path1, cur_drive + 'A', n);
    if (!disk_ok() || _dos_open(path, 2, &res_handle) != 0) {
        cur_drive ^= 1;
        sprintf(path, fmt_path2, cur_drive + 'A', n);
        if (!disk_ok() || _dos_open(path, 2, &res_handle) != 0) {
            ask_disk(n);
            goto again;
        }
    }
    file_skip(res_handle, cur_res->offset);
    return 1;
}

/* Is there a disk in the current drive?  Always yes when both data files
   were found at start-up. */
int disk_ok(void)
{
    int tries;

    if (missing_files == 0)
        return 1;
    disk_req.drive = cur_drive;
    if ((_bios_disk(4, &disk_req) & 0xff00) == 0)
        return 1;
    _bios_disk(0, &disk_req);
    for (tries = 3; tries != 0; tries--)
        if ((_bios_disk(4, &disk_req) & 0xff00) == 0)
            return 1;
    return 0;
}

/* Ask for data disk which to be put in. */
void ask_disk(int which)
{
    paused = 1;
    open_win(6, 10, 10, 16, 5, panel_buf);
    clear_regions();
    win_print_new(msg_disk0, 0, 0);
    if (which == 1)
        win_print_new(msg_disk1, 0, 2);
    else
        win_print_new(msg_disk2, 0, 2);
    win_print_new(msg_disk3, 2, 4);
    add_key_region(8, 4, 5, 0, ' ');
    wait_menu_event(0);
    close_win();
    paused = 0;
}
