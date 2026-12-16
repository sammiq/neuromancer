/* cflags: /Zi */
#include "port.h"
/* scriptops.c: the room scripts' tests of link-state bytes, in C for ports
 * (on DOS they are assembly, script_cmp and script_test in
 * src/dos/lowlevel.asm, which write the test's conditional jump into their
 * own code).  Opcodes 5-8 and 9-12 test equal, not equal, less and not
 * less, comparing signed bytes.  Each returns the address of the next op:
 * just past this one if the test holds, else past it by its skip (16 bits,
 * signed: on DOS the address wraps at 64 KB). */

#ifndef PLAT_DOS

extern signed char link_state[];

static int holds(int kind, int a, int b)
{
    switch (kind) {
    case 0:  return a == b;
    case 1:  return a != b;
    case 2:  return a < b;
    default: return a >= b;
    }
}

static unsigned word_at(const unsigned char *p)
{
    return p[0] | p[1] << 8;
}

/* op+0 opcode (5-8), op+1 state index (word), op+3 value, op+4 skip */
unsigned char *script_cmp(unsigned char *op)
{
    if (holds(op[0] - 5, link_state[word_at(op + 1)], (signed char)op[3]))
        return op + 6;
    return op + 4 + (i16)word_at(op + 4);
}

/* op+0 opcode (9-12), op+1 and op+3 state indexes, op+5 skip */
unsigned char *script_test(unsigned char *op)
{
    if (holds(op[0] - 9, link_state[word_at(op + 1)], link_state[word_at(op + 3)]))
        return op + 7;
    return op + 5 + (i16)word_at(op + 5);
}

#endif
