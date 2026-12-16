#!/usr/bin/env python3
"""Find the 8086 code in the room blocks (Rn.BIH) and site scripts (DBn.BIH)
and print the table that src/common/scripts.c uses to run it natively.

    script_table.py RESDIR            the table, as C (between the markers)
    script_table.py RESDIR --list     each routine's disassembly, for porting

RESDIR holds the unpacked resources (work/dos/res/dec, from
tools/extract_dos.sh).  Code is found by walking the scripts: a room's
enter, tick and leave entries (header words 4-6) and its object scripts'
op 22 calls; a site's op 3 calls.  From each entry the code is followed
(with ndisasm) through jumps and near calls; the bytes it can run are its
spans.  The table holds only offsets, lengths and an FNV-1a checksum of
those bytes, by which the game recognises the routine in the block it
has loaded: nothing of the game itself.

Routines with the same code (spans and bytes relative to the entry) share
a C function, named after the first block that has it: rN_enter, rN_tick,
rN_leave, rN_XXXX (object script call), dbN_XXXX (site script call);
a lone retf is script_nop."""
import glob, os, re, subprocess, sys

def w(b, o):
    return b[o] | b[o + 1] << 8

def num(path):
    return int(re.findall(r'\d+', os.path.basename(path))[0])

# --- finding the entries ---------------------------------------------------

def room_entries(b):
    """{offset: kind}; kind 'enter', 'tick', 'leave' or 'call'."""
    ents = {}
    for i, kind in ((4, 'enter'), (5, 'tick'), (6, 'leave')):
        ents.setdefault(w(b, 6 + 2 * i), kind)
    # Object scripts (room_enter, roomcode.c): header words 1-3 are tables
    # of script positions for object kinds 1-3.  Ops 0 and 3 go to entry 0
    # or entry op[1] of the object's table; the tables' lengths are not
    # stored, so entries are reached only through ops.
    tables = set()
    starts = []
    for k in (1, 2, 3):
        t = w(b, 6 + 2 * k)
        if t:
            tables.add((t, 0))
            starts.append(t)
    seen = set()
    todo = [(w(b, t), t) for t in starts]
    while todo:
        p, t = todo.pop()
        while 0 <= p < len(b) and (p, t) not in seen:
            seen.add((p, t))
            op = b[p]
            if op in (0, 3):
                n = 0 if op == 0 else b[p + 1]
                if (t, n) not in tables:
                    tables.add((t, n))
                    todo.append((w(b, t + 2 * n), t))
                break
            elif op == 16:
                break
            elif op == 4:
                p = (p + w(b, p + 1) + 1) & 0xffff
            elif 5 <= op <= 8:
                todo.append(((p + 4 + w(b, p + 4)) & 0xffff, t)); p += 6
            elif 9 <= op <= 12:
                todo.append(((p + 5 + w(b, p + 5)) & 0xffff, t)); p += 7
            elif op == 13:
                q = p + 3
                while b[q]:
                    q += 1
                todo.append(((q + 1 + w(b, q + 1)) & 0xffff, t))
                p = q + 3
            elif op == 22:
                ents.setdefault(w(b, p + 1), 'call'); p += 3
            elif op in (1, 2, 24):
                p += 2
            elif op in (17, 18, 23, 25):
                p += 1
            elif op == 19:
                p += 4
            elif op in (14, 15, 20, 21):
                p += 5
            else:
                raise SystemExit('room script: bad op %d at %04X' % (op, p))
    return ents

def site_entries(b):
    """{offset: 'call'} for a site script (run_script, software.c)"""
    branches = b[1]
    todo = [w(b, 12), w(b, 14)]
    seen = set()
    ents = {}
    while todo:
        p = todo.pop()
        while 0 <= p < len(b) and p not in seen:
            seen.add(p)
            op = b[p]
            if op == 0xff:
                break
            if op in (0, 1, 10):
                p += 4
            elif op == 2:
                p += 5
            elif op == 3:
                ents.setdefault(w(b, p + 1), 'call'); p += 3
            elif op == 4:
                n, q1, q2 = b[p + 1], w(b, p + 4), w(b, p + 6)
                todo.append(q2)
                todo += [w(b, q1 + 2 * i) for i in range(n - 1)]
                p += 8
            elif op == 5:
                todo.append(w(b, p + 3)); p += 5
            elif op in (6, 7, 11, 12, 13):
                p += 1
            elif op == 8:
                p += 6
            elif op == 9:
                todo += [w(b, p + 1 + 2 * i) for i in range(branches)]
                break
            elif op == 14:
                todo.append(p + 5 + b[p + 4]); p += 5
            elif op == 15:
                p += 7
                while b[p]:
                    p += 1
                p += 1
            else:
                raise SystemExit('site script: bad op %d at %04X' % (op, p))
    return ents

# --- following the code ----------------------------------------------------

def decode(b, o):
    out = subprocess.run(['ndisasm', '-b16', '-o%d' % o, '-'],
                         input=bytes(b[o:o + 8]), capture_output=True,
                         check=True).stdout.decode()
    line = out.splitlines()[0].split(None, 2)
    return len(line[1]) // 2, line[2] if len(line) > 2 else ''

_cache = {}

def follow(name, b, entry):
    """{offset: (length, text)} of the instructions reachable from entry"""
    seen = {}
    todo = [entry]
    while todo:
        o = todo.pop()
        while o not in seen and 0 <= o < len(b):
            key = (name, o)
            if key not in _cache:
                _cache[key] = decode(b, o)
            n, txt = _cache[key]
            seen[o] = (n, txt)
            m = txt.split()[0] if txt else ''
            tgt = re.search(r'(?:short |near )?0x([0-9a-f]+)$', txt)
            if (m.startswith('j') or m in ('call', 'loop', 'loope', 'loopne')) \
                    and tgt and 'far' not in txt and '[' not in txt:
                todo.append(int(tgt.group(1), 16))
            if m in ('ret', 'retf', 'jmp'):
                break
            o += n
    return seen

def spans(ins):
    """[(start, length)] covering the instruction bytes, merged"""
    out = []
    for o in sorted(ins):
        n = ins[o][0]
        if out and out[-1][0] + out[-1][1] >= o:
            s, l = out[-1]
            out[-1] = (s, max(l, o + n - s))
        else:
            out.append((o, n))
    return out

def normalise(b, s, l):
    """bytes s..s+l, less the block's own address: the code finds the
    block's start with call; pop bx; sub bx,IMM (81 EB), where IMM is the
    address that call pushed, two bytes before the sub"""
    c = bytearray(b[s:s + l])
    for o in range(s, s + l - 3):
        if b[o - 1] == 0x5b and b[o] == 0x81 and b[o + 1] == 0xeb \
                and w(b, o + 2) == o - 2:
            c[o - s + 2:o - s + 4] = b'\0\0'
    return bytes(c)

def fnv(b, sp):
    h = 0x811c9dc5
    for s, l in sp:
        for c in b[s:s + l]:
            h = ((h ^ c) * 0x01000193) & 0xffffffff
    return h

# --- the table -------------------------------------------------------------

def routines(resdir):
    rooms = [f for f in glob.glob(os.path.join(resdir, 'R*.BIH'))
             if re.fullmatch(r'R\d+\.BIH', os.path.basename(f))]
    sites = glob.glob(os.path.join(resdir, 'DB*.BIH'))
    if not rooms or not sites:
        raise SystemExit('script_table: no R*.BIH or DB*.BIH in ' + resdir)
    out = []
    for f in sorted(rooms, key=num) + sorted(sites, key=num):
        base = os.path.basename(f)
        b = open(f, 'rb').read()
        if base.startswith('R'):
            ents, prefix = room_entries(b), 'r%d' % num(f)
        else:
            ents, prefix = site_entries(b), 'db%d' % num(f)
        for e, kind in sorted(ents.items()):
            ins = follow(base, b, e)
            sp = spans(ins)
            shape = tuple((s - e, normalise(b, s, l)) for s, l in sp)
            name = prefix + ('_' + kind if kind != 'call' else '_%04x' % e)
            out.append(dict(res=base, entry=e, kind=kind, spans=sp,
                            sum=fnv(b, sp), shape=shape, name=name, ins=ins))
    names = {}
    for r in out:
        if [t for _, t in r['ins'].values()] == ['retf']:
            names.setdefault(r['shape'], 'script_nop')
        names.setdefault(r['shape'], r['name'])
        r['fn'] = names[r['shape']]
    return out

def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    rs = routines(sys.argv[1])
    if '--list' in sys.argv:
        shown = set()
        for r in rs:
            print('%s %04X %s -> %s' % (r['res'], r['entry'], r['kind'], r['fn']))
            if r['fn'] in shown:
                continue
            shown.add(r['fn'])
            for o in sorted(r['ins']):
                print('    %04X  %s' % (o, r['ins'][o][1]))
        return
    print('/* BEGIN GENERATED by tools/scripts/script_table.py: do not edit */')
    seen = {}
    for r in rs:
        key = tuple(x for s in r['spans'] for x in s)
        if key not in seen:
            seen[key] = 'sp%d' % len(seen)
            print('static const u16 %s[] = { %s, 0 };' % (
                seen[key], ', '.join('0x%x, %d' % s for s in r['spans'])))
    print('static const struct native natives[] = {')
    done = set()
    for r in rs:
        key = tuple(x for s in r['spans'] for x in s)
        row = (r['entry'], key, r['sum'])
        if row in done:
            continue
        done.add(row)
        print('    { 0x%04x, %s, 0x%08xUL, %s },   /* %s */' % (
            r['entry'], seen[key], r['sum'], r['fn'], r['res']))
    print('};')
    print('/* END GENERATED */')

if __name__ == '__main__':
    main()
