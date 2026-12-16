/* port_data.c: the game variables that hold pointers, which cannot keep
 * their DOS layout in dos_image (gen_port_data.py), defined here natively.
 * The rest of the game's data stays in dos_image at its DOS addresses.
 *
 * Variables the DOS program starts with a value are converted from their
 * DOS form at start-up (port_data_init): a near pointer is a DS offset,
 * DS_PTR; a far pointer is segment:offset into the load image. */

#include <setjmp.h>
#include "port.h"
#include "sdl3port.h"

extern unsigned char dos_image[];

/* the DOS copies of the variables defined here */
extern unsigned char dos_drv_names[], dos_ice_tunes[], dos_s7_words[];
extern unsigned char dos_s7_answers[], dos_thing_msgs[], dos_ice_ptr[];
extern unsigned char dos_script_base[], dos_cur_site[], dos_walk_anim[];

/* uninitialised on DOS (BSS) */
struct resource;
struct site;
struct sprite;
char *cur_op;
struct resource *cur_res;
char *cyber_gfx;
char *cyber_sprites[9];
void (*gfx_init)();
struct sprite *ice_frames[16];
char *ice_note;
struct sprite *ice_pics[2];
struct sprite *ice_tab[8];
char *ice_tune;
char *inv_entries;
unsigned char *msg_base;
unsigned char *msg_op;
unsigned char *room_info;
char *saved_font;
char *site_sprites[3];
char *text_font;
char *wide_font;
char *wrap_dst;
char *wrap_src;
jmp_buf restart_jb, cyber_jb;

/* initialised on DOS */
char *drv_names[5];
char *ice_tunes[4];
char *s7_words[20];
char *s7_answers[20];
char *thing_msgs[11];
char *ice_ptr[2];
unsigned char *script_base;
struct site *cur_site;

/* The walk animations: four directions of eight steps.  As walk.c has it;
 * the images (spr) are filled in by load_walk. */
struct walk_frame {
    int dx, dy;
    struct sprite *spr;
    int delay;
};
static struct walk_frame walk_seq[4][8];
struct walk_frame *walk_anim[4];

static unsigned word_at(const unsigned char *p)
{
    return p[0] | p[1] << 8;
}

static char *near_at(const unsigned char *p)
{
    unsigned off = word_at(p);

    return off ? DS_PTR(off) : NULL;
}

static void near_table(char **dst, const unsigned char *src, int n)
{
    int i;

    for (i = 0; i < n; i++)
        dst[i] = near_at(src + 2 * i);
}

void port_data_init(void)
{
    int d, i;

    near_table(drv_names, dos_drv_names, 5);
    near_table(ice_tunes, dos_ice_tunes, 4);
    near_table(s7_words, dos_s7_words, 20);
    near_table(s7_answers, dos_s7_answers, 20);
    near_table(thing_msgs, dos_thing_msgs, 11);
    near_table(ice_ptr, dos_ice_ptr, 2);
    script_base = (unsigned char *)near_at(dos_script_base);
    cur_site = (struct site *)near_at(dos_cur_site);

    /* DOS: walk_anim[4] near pointers to tables of 10-byte records
     * (dx, dy, far pointer to the image, delay) */
    for (d = 0; d < 4; d++) {
        const unsigned char *rec = (unsigned char *)near_at(dos_walk_anim + 2 * d);

        for (i = 0; i < 8; i++, rec += 10) {
            walk_seq[d][i].dx = (i16)word_at(rec);
            walk_seq[d][i].dy = (i16)word_at(rec + 2);
            walk_seq[d][i].spr = NULL;
            walk_seq[d][i].delay = (i16)word_at(rec + 8);
        }
        walk_anim[d] = walk_seq[d];
    }
}
