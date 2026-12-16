/* cflags: /Zi */
#include "port.h"
/* unpack.c: the Huffman unpacker for the game's packed resources, in C
 * for ports (on DOS it is assembly: src/dos/unpack.asm).
 *
 * A packed resource is its unpacked size (32 bits, little-endian), then a
 * bit stream read most significant bit first: the code tree depth first
 * (1: a leaf, followed by its byte in 8 bits; 0: a node, then its 0 and 1
 * subtrees), codes at most 16 bits long, then the codes of the bytes.  The
 * input comes from the open resource through read_chunk, 512 bytes at a
 * time. */

#ifndef PLAT_DOS

extern int read_chunk(char *dst, int n);

static unsigned char in_buf[512];
static int in_pos, in_len;
static unsigned in_byte;        /* the byte bits come from */
static int in_bits;             /* bits of it not yet used */

static i32 unp_left;            /* bytes the resource still has */

/* The tree: node 0 is the root; child[n][bit] is a node, or for a leaf
 * ~byte (negative). */
static short child[512][2];
static int nodes;

static int next_byte(void)
{
    if (in_pos == in_len) {
        in_len = read_chunk((char *)in_buf, sizeof in_buf);
        in_pos = 0;
        if (in_len <= 0) {
            in_len = 0;
            return 0;           /* past the end: as zeros */
        }
    }
    return in_buf[in_pos++];
}

static int next_bit(void)
{
    if (in_bits == 0) {
        in_byte = next_byte();
        in_bits = 8;
    }
    in_bits--;
    return (in_byte >> in_bits) & 1;
}

static int read_bits8(void)
{
    int i, v = 0;

    for (i = 0; i < 8; i++)
        v = v << 1 | next_bit();
    return v;
}

/* Read the subtree at depth; returns its node, or ~byte for a leaf. */
static int read_tree(int depth)
{
    int n;

    if (next_bit())
        return ~read_bits8();
    if (depth >= 16 || nodes >= 511) {
        printf("unpack: bad code tree\n");
        exit(1);
    }
    n = nodes++;
    child[n][0] = (short)read_tree(depth + 1);
    child[n][1] = (short)read_tree(depth + 1);
    return n;
}

/* Start unpacking the resource open in res_handle. */
void unpack_init(void)
{
    int root;

    in_pos = in_len = 0;
    in_bits = 0;
    unp_left = next_byte();
    unp_left |= (i32)next_byte() << 8;
    unp_left |= (i32)next_byte() << 16;
    unp_left |= (i32)next_byte() << 24;
    nodes = 0;
    root = read_tree(0);
    if (root < 0) {             /* a single byte value: a tree of one leaf */
        child[0][0] = child[0][1] = (short)root;
        nodes = 1;
    }
}

/* Unpack up to max bytes (under 64 KB) to dst; returns how many.  As the
 * DOS code: max, unless the resource has fewer left. */
int unpack_file(void *dst, i32 max)
{
    unsigned char *out = dst;
    i32 n, i;
    int node;

    n = max <= unp_left ? max : unp_left;
    unp_left -= n;
    for (i = 0; i < n; i++) {
        node = 0;
        do
            node = child[node][next_bit()];
        while (node >= 0);
        out[i] = (unsigned char)~node;
    }
    return (int)n;
}

#endif
