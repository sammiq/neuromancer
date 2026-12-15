"""Generate the MASM 5.0 source (BLOB.ASM) of NEURO.EXE's own code and data.

Everything comes from src/: compiler listings (cl /Fa) of the C files and
the hand-written .asm files, spliced at their original addresses as given by
symbols.txt and layout.json, so that the result is one module that LINK
joins with the C library (SLIBCE.LIB) into the original EXE.  Within our
segments every byte must come from source; the only gap allowed is a
module's alignment pad.  Symbols nobody defines become labels at their
address (in uninitialised space) or, outside our segments, externals of the
C library.  A far symbol whose offset puts it past the end of its named
segment (the original addressed it from that segment's frame) gets no
label: references become SEG_x_org+offset.  MSC's segment words for far
objects ($Tnnnnn DW SEG _x) are dropped from the listings: references use
the ones in strings.asm, named segof__x in symbols.txt.

Game content ("ORIGINAL" in the data sources) is read from DIR/<source>.inc
(--content DIR, never committed); --export-content EXE writes those files
from the user's own (unpacked) EXE.  Relocation order is set after linking
(order_relocs.py).

usage: gen_blob_asm.py LAYOUT.JSON SYMBOLS_DIR OUT.ASM [--content DIR]
                       [--export-content NEURO_UNPACKED.EXE] [LISTING.ASM ...]
"""
import glob
import json
import os
import re
import struct
import sys


def load_exe(path):
    d = open(path, "rb").read()
    nrel, hdr = struct.unpack_from("<HH", d, 6)
    relo = struct.unpack_from("<H", d, 0x18)[0]
    img = d[hdr * 16:]
    sites = {}
    for i in range(nrel):
        off, seg = struct.unpack_from("<HH", d, relo + 4 * i)
        a = seg * 16 + off
        sites[a] = struct.unpack_from("<H", img, a)[0]
    return img, sites


def exepack_reloc_order(path):
    """Relocation addresses in the order stored in an EXEPACK stub's table."""
    d = open(path, "rb").read()
    msg = b"Packed file is corrupt"
    i = d.find(msg) + len(msg)
    order = []
    for sec in range(16):
        n = struct.unpack_from("<H", d, i)[0]
        i += 2
        for _ in range(n):
            order.append(sec * 0x10000 + struct.unpack_from("<H", d, i)[0])
            i += 2
    return order


def load_symbols(path, segs, bases=None):
    """path: a symbols file, or a directory whose symbols*.txt are all read."""
    if os.path.isdir(path):
        files = sorted(glob.glob(os.path.join(path, "symbols*.txt")))
    else:
        files = [path]
    syms, seen = [], {}
    for f in files:
        for x in _load_symbol_file(f, segs, bases):
            prev = seen.get(x["name"])
            if prev and prev["addr"] != x["addr"]:
                raise SystemExit(f"{f}: {x['name']} defined at {x['addr']:#x} and {prev['addr']:#x}")
            if not prev:
                seen[x["name"]] = x
                syms.append(x)
            elif x["size"] or x["unmatched"]:
                prev["size"], prev["unmatched"] = x["size"], x["unmatched"]
    return syms


def _load_symbol_file(path, segs, bases=None):
    by_name = {s["name"]: s for s in segs}
    lib = os.path.basename(path).startswith("symbols_lib")
    syms = []
    for line in open(path):
        line = line.split("#")[0].split()
        if not line:
            continue
        name, loc, typ = line[:3]
        # size "unmatched": compiled, but its original bytes are kept
        unmatched = len(line) > 3 and line[3] == "unmatched"
        size = int(line[3], 0) if len(line) > 3 and not unmatched else None
        seg, off = loc.split(":")
        off = int(off, 16)
        if seg in ("CS", "DS") and bases:
            addr = bases[seg] + off
        elif seg == "CS":
            addr = by_name["_TEXT"]["start"] + off
        elif seg == "DS":
            addr = by_name["_DATA"]["start"] + off
        else:
            addr = (by_name[seg]["start"] & ~0xF) + off
        x = {"name": name, "addr": addr, "type": typ, "size": size,
             "unmatched": unmatched, "lib": lib}
        if seg not in ("CS", "DS") and addr >= by_name[seg]["end"]:
            # addressed from seg's frame but lying past its end: referenced
            # as an anchor at the segment's start plus off
            x["beyond"] = (seg, off)
        syms.append(x)
    return syms


def parse_listing(path, tag, seg_names=None):
    """Return (code_lines, public_names, extern_names) from a cl /Fa listing."""
    lines = open(path, errors="replace").read().replace("\r", "").split("\n")
    code, publics, externs = [], set(), set()
    data_blocks = []  # hand-written data: (segment, lines) per SEGMENT block
    in_data = None
    segwords = {}     # $Tnnnnn -> label of the original segment word
    in_code = in_const = False
    # code segments: _TEXT, or NAME_TEXT for far code (medium model); the
    # code is spliced by address, whatever segment it is in
    code_segs = {m.group(1) for m in (re.match(r"\s*(\w+)\s+SEGMENT\b.*'CODE'", l) for l in lines) if m}
    code_segs.add("_TEXT")
    hand = hand_written(path)
    for ln in lines:
        s = ln.strip()
        if re.match(r"EXTRN\s", s):
            externs.add(s.split()[1].split(":")[0])
            continue
        m = re.match(r"(\w+)\s+(SEGMENT|ENDS)\b", s)
        if m and m.group(1) in code_segs:
            in_code = m.group(2) == "SEGMENT"
            continue
        if hand and m:
            # a data segment of a hand-written source
            if m.group(2) == "SEGMENT":
                in_data = m.group(1)
                data_blocks.append((in_data, []))
            else:
                in_data = None
            continue
        if in_data:
            t = s.split(";")[0].rstrip() if not re.search(r"'[^']*;", s) else s
            if t.startswith("PUBLIC"):
                publics.add(t.split()[1])
            elif t:
                data_blocks[-1][1].append(t)
            continue
        if re.match(r"CONST\s+SEGMENT\s*$", s):
            in_const = True
            continue
        if re.match(r"CONST\s+ENDS\b", s):
            in_const = False
            continue
        if in_const:
            # the only data allowed: the segment words MSC makes for far
            # objects; the original's word is named segof_<name>
            m = re.match(r"(\$T\d+)\s+DW\s+SEG\s+(\w+)\s*$", s)
            if not m and re.match(r"ORG\s+\$\+\d+\s*$", s):
                continue    # skips words of earlier $T, which are dropped too
            if not m:
                raise SystemExit(f"{path}: data in listing not supported yet ({s})")
            segwords[m.group(1)] = f"segof_{m.group(2)}"
            continue
        if re.match(r"(_DATA|CONST|_BSS)\s+SEGMENT\b", s) and "PUBLIC" not in s:
            raise SystemExit(f"{path}: data in listing not supported yet ({s})")
        if hand and not in_code and s.startswith("ASSUME"):
            code.append(ln)   # the file's own assumptions, for its code
            continue
        if not in_code or not s or s.startswith(";"):
            continue
        if s.startswith("ASSUME") and not hand:
            continue
        if s.startswith("PUBLIC"):
            publics.add(s.split()[1])
        ln = re.sub(r"\$T\d+\b", lambda m: segwords.get(m.group(0), m.group(0)), ln)
        # make compiler-local labels ($F123, $EX45, ...) unique per listing
        ln = re.sub(r"\$([A-Z]*\d+)", lambda m: f"${m.group(1)}_{tag}", ln)
        code.append(ln)
    if hand:
        # hand-written: comments may mention anything, so drop them
        code = [ln.split(";")[0].rstrip() for ln in code]
        # its own names for segments (in ASSUME) become the layout's
        if seg_names:
            pat = re.compile(r"\b(" + "|".join(map(re.escape, seg_names)) + r")\b")
            code = [pat.sub(lambda m: seg_names[m.group(1)], ln) if "ASSUME" in ln else ln
                    for ln in code]
        code = local_labels([ln for ln in code if ln], publics, tag)
    return code, publics, externs, [(seg, ls, path) for seg, ls in data_blocks if ls]


class Content:
    """Game content: the bytes behind 'ORIGINAL'.  Kept as readable MASM data
    in DIR/<source>.inc (never committed), one entry per object:

        @name           (or @name+off for 'ORIGINAL n' at byte off of name)
        \tdb\t'text', 0

    With img given (export), the entries are made from the user's EXE and
    written out at the end; otherwise they are read from DIR."""

    def __init__(self, path, img=None):
        self.path, self.img = path, img
        self.files = {}   # source -> {key: lines}
        if img is None:
            for f in sorted(os.listdir(path)) if os.path.isdir(path) else []:
                if f.lower().endswith(".inc"):
                    self.files[f[:-4].lower()] = self._read(os.path.join(path, f))

    @staticmethod
    def _read(path):
        out, cur = {}, None
        for ln in open(path, errors="replace").read().replace("\r", "").split("\n"):
            if ln.startswith("@"):
                cur = out.setdefault(ln[1:].strip(), [])
            elif cur is not None and ln.strip() and not ln.lstrip().startswith(";"):
                cur.append(ln)
        return out

    def get(self, source, key, a, n):
        src = os.path.splitext(os.path.basename(source))[0].lower()
        if self.img is not None:
            lines = format_bytes(self.img[a:a + n])
            self.files.setdefault(src, {})[key] = lines
            return lines
        lines = self.files.get(src, {}).get(key)
        if lines is None:
            raise SystemExit(f"{source}: no content for {key} in {self.path}/{src}.inc "
                             f"(export it once with build_dos.sh --export-content)")
        size = sum(data_size(ln) or 0 for ln in lines)
        if size != n or any(data_size(ln) is None for ln in lines):
            raise SystemExit(f"{self.path}/{src}.inc: {key} is {size} bytes, {n} expected")
        return lines

    def write(self):
        os.makedirs(self.path, exist_ok=True)
        for src, entries in self.files.items():
            out = [f"; Game content for src/dos/{src}.asm, exported from the user's own",
                   "; NEURO.EXE.  Copyrighted: never commit (see .gitignore).", ""]
            for key, lines in entries.items():
                out += [f"@{key}"] + lines + [""]
            open(os.path.join(self.path, src + ".inc"), "w").write("\n".join(out))


def format_bytes(data):
    """MASM db lines for data: printable runs as 'strings', the rest as
    numbers; a new line after each 0 that ends a string."""
    items, run = [], ""
    for b in data:
        if 32 <= b < 127 and b != 0x27:
            run += chr(b)
            continue
        if run:
            items.append(f"'{run}'")
            run = ""
        items.append(f"0{b:X}h" if b > 9 else str(b))
    if run:
        items.append(f"'{run}'")
    lines, cur = [], []
    for it in items:
        if cur and (len(", ".join(cur + [it])) > 64):
            lines.append(cur)
            cur = []
        if it.startswith("'") and len(it) > 64:
            while len(it) > 64:   # split long strings
                lines.append(cur + [it[:63] + "'"])
                cur, it = [], "'" + it[63:]
        cur.append(it)
        if it == "0" and len(cur) > 1 and cur[-2].startswith("'"):
            lines.append(cur)
            cur = []
    if cur:
        lines.append(cur)
    return ["\tdb\t" + ", ".join(l) for l in lines]


def splice_data(segsrc, lines, seg_names, segs, by_name, all_addrs, img, sites,
                spliced, defined, data_names, content=None, source=""):
    """Splice a data block of a hand-written source.  Every label in it must
    be in symbols.txt; each object runs from its label to the next known
    symbol (or the segment's end).  'name ORIGINAL' stands for the object's
    bytes in the user's EXE (game content is never written in source).
    'ORIGINAL n' inside an object stands for its next n bytes there.
    'dd name' (a far pointer) and 'dw SEG name' keep their fixups: LINK
    makes the relocations.  Returns the number of segment words
    left to the relocation records."""
    segname = seg_names.get(segsrc, segsrc)
    sg = next((x for x in segs if x["name"] == segname), None)
    if sg is None:
        raise SystemExit(f"data segment {segsrc}: not in layout.json (give it a \"source\" name)")
    chunks, cur = [], None
    for ln in lines:
        m = re.match(r"(\w+)\s+(LABEL|DB|DW|DD|ORIGINAL)\b", ln, re.I)
        if m:
            name = m.group(1)
            if name not in by_name:
                raise SystemExit(f"data label {name} needs an address in symbols.txt")
            a = by_name[name]["addr"]
            defined.add(name)
            if cur is None or a != cur[0]:
                cur = (a, [])
                chunks.append(cur)
            cur[1].append(f"PUBLIC {name}")
        elif cur is None:
            if any(c[0] == sg["start"] for c in chunks) or chunks:
                raise SystemExit(f"{segsrc}: data before the first label")
            cur = (sg["start"], [])
            chunks.append(cur)
        cur[1].append(ln)
    nrel = 0
    for a, body in chunks:
        first = next((re.match(r"(\w+)", l).group(1) for l in body
                      if re.match(r"\w+\s+(LABEL|DB|DW|DD|ORIGINAL)\b", l, re.I)), None)
        pos = a       # running address, for inline 'ORIGINAL n'
        exact, exact_fail = True, None  # every line so far had a known size
        if not sg["start"] <= a < sg["end"]:
            raise SystemExit(f"{segsrc}: object at {a:#x} is outside {segname}")
        end = next((b for b in all_addrs if b > a), sg["end"])
        end = min(end, sg["end"])
        size = end - a
        out = []
        for ln in body:
            m = re.match(r"(\w+)\s+ORIGINAL\s*$", ln, re.I)
            if m:
                if [l for l in body if not re.match(r"PUBLIC\b|\w+\s+LABEL\b", l)] != [ln]:
                    raise SystemExit(f"{m.group(1)}: ORIGINAL must be the whole object")
                if sites and any(x in sites for x in range(a, end)):
                    raise SystemExit(f"{m.group(1)}: ORIGINAL over a relocation")
                out.append(f"{m.group(1)} LABEL BYTE")
                out += content.get(source, m.group(1), a, end - a)
                continue
            m = re.match(r"ORIGINAL\s+(\w+)\s*$", ln, re.I)
            if m:
                # n bytes of game content inside an object, from the EXE
                if not exact:
                    raise SystemExit(f"{segsrc}: can't place 'ORIGINAL {m.group(1)}' after '{exact_fail}'")
                n = int(m.group(1).rstrip("hH"), 16 if m.group(1)[-1] in "hH" else 10)
                if sites and any(x in sites for x in range(pos, pos + n)):
                    raise SystemExit(f"{first}+{pos - a:X}: ORIGINAL over a relocation")
                out += content.get(source, f"{first}+{pos - a:X}", pos, n)
                pos += n
                continue
            sz = 0 if re.match(r"PUBLIC\b", ln) else data_size(ln)
            if sz is None:
                exact, exact_fail = False, ln
            else:
                pos += sz
            out += group_offsets([ln], data_names)
        spliced[a] = (size, out)
    return nrel


def strip_comment(ln):
    """ln without its ; comment (a ; inside 'quotes' is data)."""
    m = re.match(r"((?:[^';]|'[^']*')*)", ln)
    return m.group(1).rstrip()


def data_size(ln):
    """Bytes a simple data line assembles to (LABEL: 0), or None if unsure:
    db/dw/dd with comma-separated numbers, names, 'strings' and n dup (x)."""
    m = re.match(r"(?:\w+\s+)?(DB|DW|DD|LABEL)\b\s*(.*)$", strip_comment(ln).strip(), re.I)
    if not m:
        return None
    kind = m.group(1).upper()
    if kind == "LABEL":
        return 0
    unit = {"DB": 1, "DW": 2, "DD": 4}[kind]
    total = 0
    for item in re.findall(r"\s*('[^']*'|[^,']+)\s*(?:,|$)", m.group(2)):
        item = item.strip()
        d = re.match(r"(.+?)\s+DUP\s*\(\s*[^()]*\)$", item, re.I)
        if item.startswith("'"):
            if unit != 1:
                return None
            total += len(item) - 2
        elif d:
            try:
                n = eval(re.sub(r"\b([0-9][0-9A-F]*)[hH]\b", r"0x\1", d.group(1)))
            except Exception:
                return None
            total += n * unit
        elif re.match(r"[\w+\-*:. ]+$", item):
            total += unit
        else:
            return None
    return total


def hand_written(path):
    """A source in src/dos/*.asm rather than a compiler listing."""
    head = open(path, errors="replace").read(2000).split("\n")
    return not any(re.match(r"\s*TITLE\s+\S+\.C\s*$", l, re.I) for l in head)


def local_labels(code, publics, tag):
    """Hand-written sources share one BLOB.ASM: give their labels that are
    not PUBLIC a per-file suffix so that two files may use the same name."""
    names = set()
    for ln in code:
        m = re.match(r"(\w+):", ln) or re.match(r"(\w+)\s+(LABEL|DW|DB|DD|EQU|=)\b", ln, re.I)
        if m and m.group(1) not in publics:
            names.add(m.group(1))
    if not names:
        return code
    pat = re.compile(r"\b(" + "|".join(map(re.escape, sorted(names))) + r")\b")
    out = []
    for ln in code:
        c = ln.find(";")
        head, tail = (ln, "") if c < 0 else (ln[:c], ln[c:])
        out.append(pat.sub(lambda m: f"{m.group(1)}_L{tag}", head) + tail)
    return out


def group_offsets(code, data_names):
    """OFFSET of a DGROUP symbol must be group-relative (as in the compiler's
    own object); MASM makes a plain OFFSET segment-relative."""
    def fix(m):
        return f"OFFSET DGROUP:{m.group(1)}" if m.group(1) in data_names else m.group(0)
    return [re.sub(r"OFFSET\s+(\w+)", fix, ln) for ln in code]


def logic_imm16(code):
    """MSC encodes and/or/xor of a word with a full 16-bit immediate (81 /r);
    MASM would pick the sign-extended byte form (83 /r) for a small value.
    Assemble with a placeholder that needs 16 bits, then back up over it
    and write the real value."""
    out = []
    for ln in code:
        m = re.match(r"\t(and|or|xor)\t(WORD PTR [^,]+|bx|cx|dx|si|di|bp|sp),(-?\d+|\d[0-9A-Fa-f]*[hH])\s*(;.*)?$", ln)
        v = None
        if m:
            t = m.group(3)
            v = int(t[:-1], 16) if t[-1] in "hH" else int(t)
            if v >= 0xFF80:
                v -= 0x10000
        if m and -128 <= v <= 127:
            op, dst, v = m.group(1), m.group(2), v & 0xFFFF
            out += [f"\t{op}\t{dst},7F7Fh", "\tORG\t$-2", f"\tdw\t0{v:04X}h"]
        else:
            out.append(ln)
    return out


def rep_prefix(code):
    """MSC 5.0 lists struct copies as 'rep movsw' but its object code uses
    the F2 prefix (repne), which MASM only emits for 'repne'."""
    return [re.sub(r"^(\s*)rep(\s+movs[bw])", r"\1repne\2", ln) for ln in code]


def near_far_calls(code):
    """The compiler calls a FAR function in its own segment as 'push cs' +
    'call _f'; MASM needs 'call NEAR PTR _f' when _f is defined later."""
    out = []
    for ln in code:
        if out and re.match(r"\s*push\s+cs\s*$", out[-1]):
            ln = re.sub(r"^(\s*call\s+)(\w+)\s*$", r"\1NEAR PTR \2", ln)
        out.append(ln)
    return out


def main(*args):
    args = list(args)
    content_dir, export_exe = None, None
    if "--content" in args:
        i = args.index("--content")
        content_dir = args.pop(i + 1)
        args.pop(i)
    if "--export-content" in args:
        i = args.index("--export-content")
        export_exe = args.pop(i + 1)
        args.pop(i)
    layout_path, sym_path, out_path, *listings = args
    lay = json.load(open(layout_path))
    img, sites = load_exe(export_exe) if export_exe else (None, {})
    content = Content(content_dir, img)
    segs = lay["segments"]
    for s in segs:
        s["start"], s["end"] = int(s["start"], 16), int(s["end"], 16)
        s["init_end"] = s["start"] if s.get("uninit") else s["end"]
    syms = load_symbols(sym_path, segs, {k: int(v, 16) for k, v in lay["bases"].items()})
    by_name = {x["name"]: x for x in syms}

    # every object boundary (not addresses formed past an object's frame)
    all_addrs = sorted({x["addr"] for x in syms if not x.get("beyond")})
    beyond = {x["name"]: x["beyond"] for x in syms if x.get("beyond")}
    anchors = {}
    for seg, _ in beyond.values():
        anchors[seg] = next(t for t in segs if t["name"] == seg)["start"]
    syms = [x for x in syms if not x.get("beyond")]
    syms += [{"name": f"{seg}_org", "addr": a, "type": "BYTE", "size": None,
              "unmatched": False, "lib": False} for seg, a in anchors.items()]

    def beyond_refs(code):
        if not beyond:
            return code
        names = "|".join(map(re.escape, beyond))
        seg_pat = re.compile(r"\bSEG\s+(" + names + r")\b")
        pat = re.compile(r"\b(" + names + r")\b")
        def fix(m):
            seg, off = beyond[m.group(1)]
            return f"({seg}_org+0{off:X}h)"
        return [pat.sub(fix, seg_pat.sub(lambda m: f"SEG {beyond[m.group(1)][0]}_org", ln))
                for ln in code]

    def ours(a):
        """The segment of ours that address a lies in (None: the library's)."""
        return next((t for t in segs if t["start"] + int(t.get("reserved", "0"), 16) <= a < t["end"]), None)

    seg_names = {s["source"]: s["name"] for s in segs if "source" in s}
    spliced = {}      # addr -> (size, code lines, from a compiler listing)
    data_blocks = []  # (segment, lines, file) from hand-written data sources
    defined = set()
    in_group = {n: g for g, ns in lay["groups"].items() for n in ns}
    dgroup_base = int(lay["bases"]["DS"], 16)
    data_names = {x["name"] for x in syms if x["type"] in ("BYTE", "WORD", "DWORD")
                  and dgroup_base <= x["addr"] < dgroup_base + 0x10000}
    for i, lst in enumerate(listings):
        code, publics, externs, blocks = parse_listing(lst, i, seg_names)
        data_blocks += blocks
        code = beyond_refs(code)
        procs = {m.group(1) for m in (re.match(r"\s*(\w+)\s+PROC\b", ln) for ln in code) if m}
        for name in publics:
            if name in by_name and by_name[name].get("unmatched"):
                raise SystemExit(f"{lst}: {name} is 'unmatched': every function must match now")
            if name not in by_name or (name in procs and not by_name[name]["size"]):
                raise SystemExit(f"{lst}: {name} needs an address{' and size' if name in procs else ''} in symbols.txt")
            defined.add(name)
        compiled = not hand_written(lst)
        if compiled:
            code = logic_imm16(rep_prefix(near_far_calls(group_offsets(code, data_names))))
        else:
            code = logic_imm16(code)
        cur, lead = None, []
        assume = []       # ASSUMEs in effect (hand-written code), restated per splice
        for ln in code:   # a listing may hold several functions: split at PROC
            m = re.match(r"\s*(\w+)\s+PROC\b", ln)
            if not m:     # or at data with an address and size, e.g. in far code
                m = re.match(r"(\w+)\s+(DB|DW|DD)\b", ln, re.I)
                if m and not (m.group(1) in by_name and by_name[m.group(1)]["size"]):
                    m = None
            if m:
                cur = by_name[m.group(1)]
                spliced[cur["addr"]] = (cur["size"], lead or list(assume), compiled)
                lead = []
            if re.match(r"\s*ASSUME\b", ln):
                assume.append(ln)
            if cur:
                spliced[cur["addr"]][1].append(ln)
            else:
                lead.append(ln)   # EQUs and such before the first PROC
        missing = externs - set(by_name) - set(beyond) - {"__acrtused"}
        if missing:
            raise SystemExit(f"{lst}: unknown externals {sorted(missing)}; add them to symbols.txt")

    for segsrc, lines, source in data_blocks:
        before = set(spliced)
        splice_data(segsrc, lines, seg_names, segs, by_name, all_addrs,
                    img, sites, spliced, defined, data_names, content, source)
        for a in set(spliced) - before:
            spliced[a] = spliced[a] + (False,)
    if export_exe:
        content.write()

    # symbols nobody defined: labels in our segments, else the library's
    labels, extern = {}, []
    for x in syms:
        if x["name"] in defined:
            continue
        if not x.get("lib") and ours(x["addr"]):
            labels.setdefault(x["addr"], []).append(x)
        elif not x.get("lib"):
            raise SystemExit(f"{x['name']} at {x['addr']:#x}: in none of our segments, and not a library symbol")
        else:
            extern.append(x)

    body = []
    for s in segs:
        body.append(f"{s['name']} SEGMENT {s['align']} {s.get('combine', 'PUBLIC')} '{s['class']}'")
        if s["class"] == "CODE":
            body.append(f"ASSUME CS:{s['name']}")
        body.append("ASSUME DS:DGROUP, SS:DGROUP")
        emit(body, s, labels, spliced)
        body.append(f"{s['name']} ENDS")
        body.append("")

    # externals of the C library: only those referenced, so that LINK pulls
    # in no module the original did not have
    text = "\n".join(body)
    used = [x for x in extern if re.search(r"\b" + re.escape(x["name"]) + r"\b", text)]
    out = ["; GENERATED by gen_blob_asm.py: game code and data from src/ (and the",
           "; game content from src/dos/content) -- do not commit", ""]
    for g, names in lay["groups"].items():
        out.append(f"{g} GROUP {','.join(names)}")
    out.append("")
    code_ext = [x for x in used if x["addr"] < dgroup_base]
    data_ext = [x for x in used if x["addr"] >= dgroup_base]
    out += ["_TEXT SEGMENT BYTE PUBLIC 'CODE'"]
    out += [f"EXTRN {x['name']}:{x['type'] if x['type'] in ('NEAR', 'FAR') else 'NEAR'}" for x in code_ext]
    out += ["_TEXT ENDS", "_DATA SEGMENT WORD PUBLIC 'DATA'"]
    out += [f"EXTRN {x['name']}:{x['type']}" for x in data_ext]
    out += ["_DATA ENDS", ""]
    out += body
    out.append("END")
    open(out_path, "w", newline="\r\n").write("\n".join(out) + "\n")


def emit(out, seg, labels, spliced):
    """Our part of a segment: labels, spliced code and data, and ORG over
    uninitialised space.  The only gap allowed is a module's alignment pad
    to an even address: nop after compiled code, 00 (LINK) after MASM."""
    a = seg["start"] + int(seg.get("reserved", "0"), 16)
    end, init_end = seg["end"], seg["init_end"]
    org = a       # what MASM's offset 0 is in this segment
    stops = sorted(b for b in list(labels) + list(spliced) if a <= b < end)
    prev = None   # the last splice: was it compiled?
    while a < end:
        if a in labels:
            for x in labels[a]:
                out.append(f"{x['name']} LABEL {x['type']}")
                out.append(f"PUBLIC {x['name']}")
        if a in spliced:
            size, code, compiled = spliced[a]
            # The compiler pads each object's code to a WORD boundary with
            # a trailing nop; keep it only if the original has it too, i.e.
            # if the function's size has room for it.  MASM checks the size.
            mark = f"SPLICE_{a:05X}"
            out.append(f"{mark} LABEL BYTE")
            if code and re.match(r"^\s*nop\s*$", code[-1]):
                out.extend(code[:-1])
                out += [f"IF ($ - {mark}) LT {size}", "\tnop", "ENDIF"]
            else:
                out.extend(code)
            out.append(f"\t.ERRNZ ($ - {mark}) - {size}")
            out.append("ASSUME DS:DGROUP, SS:DGROUP")
            a += size
            prev = compiled
            continue
        nxt = next((b for b in stops if b > a), end)
        if a >= init_end:
            # ORG emits no data records, so LINK leaves this space to the
            # loader (counted in minalloc) instead of writing zeros
            out.append(f"\tORG {nxt - org}")
            a = nxt
            continue
        if nxt == a + 1 and a & 1 and seg["class"] == "CODE" and prev is not None:
            out.append("\tnop" if prev else "\tdb 0")
            a = nxt
            continue
        raise SystemExit(f"{seg['name']}: nothing from source at {a:#x}-{nxt:#x}")


if __name__ == "__main__":
    main(*sys.argv[1:])
