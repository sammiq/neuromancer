#!/usr/bin/env python3
"""List the variables src/common declares extern, with their declared types.

Usage: c_externs.py FILE.c...   prints  name<TAB>pointer|plain<TAB>declaration
Each file is read as the port's compiler sees it (cc -E, PLAT_DOS unset).
A variable is "pointer" when its declarator has a * (a pointer, an array of
pointers, a pointer to a function) or its struct type holds a pointer.
Function declarations are skipped.  A port must define every "pointer"
variable itself (src/sdl3/port_data.c, or natively in the C that owns its
type); "plain" ones live in the DOS data image (gen_port_data.py).  Run it
after changing declarations to see whether that list has changed."""
import os, re, subprocess, sys


def strip(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    return re.sub(r'^\s*#.*$', '', s, flags=re.M)


def split_top(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    out.append(cur)
    return out


def scan(files):
    structs_with_ptr = set()
    decls = {}
    for f in files:
        inc = os.path.dirname(os.path.abspath(f))
        s = strip(subprocess.run([os.environ.get('CC', 'cc'), '-E', '-P', '-I', inc, f],
                                 check=True, capture_output=True, text=True).stdout)
        for m in re.finditer(r'struct\s+(\w+)\s*\{(.*?)\}\s*;', s, re.S):
            if '*' in m.group(2):
                structs_with_ptr.add(m.group(1))
        for m in re.finditer(r'\bextern\s+([^;]*);', s):
            d = ' '.join(m.group(1).split())
            # the type: words up to the first declarator
            tm = re.match(r'((?:(?:struct|unsigned|signed|const)\s+)*\w+)\s*(.*)', d)
            if not tm:
                continue
            base, rest = tm.groups()
            for dcl in split_top(rest):
                dcl = dcl.strip()
                fp = re.match(r'\(\s*\*\s*(\w+)\s*\)', dcl)
                if fp:
                    decls.setdefault(fp.group(1), (True, base + ' ' + dcl))
                    continue
                nm = re.match(r'(\**)\s*(\w+)\s*(\(|\[|$)', dcl)
                if not nm or nm.group(3) == '(':
                    continue
                st = re.match(r'struct\s+(\w+)', base)
                ptr = (bool(nm.group(1)) or bool(st and st.group(1) in structs_with_ptr)
                       or base == 'jmp_buf')
                old = decls.get(nm.group(2))
                if old is None or ptr:
                    decls[nm.group(2)] = (ptr, base + ' ' + dcl)
    return decls


if __name__ == '__main__':
    for name, (ptr, d) in sorted(scan(sys.argv[1:]).items()):
        print('%s\t%s\t%s' % (name, 'pointer' if ptr else 'plain', d))
