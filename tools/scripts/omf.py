"""Minimal reader for Microsoft OMF object files and libraries (.OBJ / .LIB).

Enough to recover, per module: its name, segments (name/class/length), public
symbols, the bytes it contributes to each segment, and which of those bytes
are fixup locations (so callers can mask them when comparing to a binary).
"""
import struct


class Segment:
    def __init__(self, name, cls, length):
        self.name, self.cls, self.length = name, cls, length
        self.data = bytearray(length)
        self.fixed = bytearray(length)  # 1 where a fixup patches the byte
        self.fixups = []

    def __repr__(self):
        return f"Segment({self.name},{self.cls},{self.length:#x})"


class Fixup:
    """kind: OMF location type (1=offset16, 2=segment, 3=far ptr, 9=offset16
    loader-resolved); tkind: seg/group/ext/frame; target: Segment, group
    name, extern name or frame number."""
    def __init__(self, loc, kind, seg_rel, tkind, target, disp, fmethod, fidx):
        self.loc, self.kind, self.seg_rel = loc, kind, seg_rel
        self.tkind, self.target, self.disp = tkind, target, disp
        self.fmethod, self.fidx = fmethod, fidx


class Module:
    def __init__(self):
        self.name = None
        self.segments = []   # index 1.. -> Segment
        self.groups = []
        self.publics = {}    # name -> (segment, offset)
        self.externs = []
        self.communals = []


def _index(b, p):
    v = b[p]
    if v & 0x80:
        return ((v & 0x7F) << 8) | b[p + 1], p + 2
    return v, p + 1


def _name(b, p):
    n = b[p]
    return b[p + 1:p + 1 + n].decode("latin-1"), p + 1 + n


def parse_records(b):
    """Yield (type, body, offset) for each OMF record in b."""
    p = 0
    while p + 3 <= len(b):
        t = b[p]
        ln = struct.unpack_from("<H", b, p + 1)[0]
        body = b[p + 3:p + 3 + ln - 1]
        yield t, body, p
        p += 3 + ln


def read_modules(path):
    b = open(path, "rb").read()
    mods = []
    page = 16
    if b[0] == 0xF0:  # library header record: page size = length + 3
        page = struct.unpack_from("<H", b, 1)[0] + 3
    p = page if b[0] == 0xF0 else 0
    while p < len(b):
        t = b[p]
        if t == 0xF1:  # library end
            break
        if t != 0x80:  # skip padding between modules
            p += 1
            continue
        m, end = _read_module(b, p)
        mods.append(m)
        p = end
        if b[0] == 0xF0:
            p = (p + page - 1) // page * page
    return mods


def _read_module(b, start):
    m = Module()
    lnames = [None]
    segs = [None]
    last = None  # (segment, offset) of the previous LEDATA/LIDATA
    frame_threads, target_threads = {}, {}
    p = start
    while True:
        t = b[p]
        ln = struct.unpack_from("<H", b, p + 1)[0]
        body = b[p + 3:p + 3 + ln - 1]
        p += 3 + ln
        if t == 0x80:
            m.name, _ = _name(body, 0)
        elif t == 0x96:
            q = 0
            while q < len(body):
                n, q = _name(body, q)
                lnames.append(n)
        elif t == 0x98:
            attr = body[0]
            q = 1
            if attr >> 5 == 0:  # absolute segment: frame + offset
                q += 3
            length = struct.unpack_from("<H", body, q)[0]
            if attr & 2:
                length = 0x10000
            q += 2
            ni, q = _index(body, q)
            ci, q = _index(body, q)
            s = Segment(lnames[ni], lnames[ci], length)
            s.align = attr >> 5
            s.combine = (attr >> 2) & 7
            segs.append(s)
            m.segments.append(s)
        elif t == 0x9A:
            ni, q = _index(body, 0)
            m.groups.append(lnames[ni])
        elif t in (0x90, 0xB6):  # PUBDEF / LPUBDEF
            gi, q = _index(body, 0)
            si, q = _index(body, q)
            if si == 0:
                q += 2
            while q < len(body):
                n, q = _name(body, q)
                off = struct.unpack_from("<H", body, q)[0]
                q += 2
                _, q = _index(body, q)
                m.publics[n] = (segs[si], off)
        elif t in (0x8C, 0xB4):  # EXTDEF / LEXTDEF
            q = 0
            while q < len(body):
                n, q = _name(body, q)
                _, q = _index(body, q)
                m.externs.append(n)
        elif t in (0xB0, 0xB8):  # COMDEF / LCOMDEF: communal variables are externs too
            q = 0
            while q < len(body):
                n, q = _name(body, q)
                _, q = _index(body, q)
                dtype = body[q]
                q += 1
                for _ in range(2 if dtype == 0x61 else 1):
                    q = _skip_comdef_len(body, q)
                m.externs.append(n)
                m.communals.append(n)
        elif t == 0xA0:  # LEDATA
            si, q = _index(body, 0)
            off = struct.unpack_from("<H", body, q)[0]
            data = body[q + 2:]
            s = segs[si]
            s.data[off:off + len(data)] = data
            last = (s, off)
        elif t == 0xA2:  # LIDATA (iterated) -- expand
            si, q = _index(body, 0)
            off = struct.unpack_from("<H", body, q)[0]
            data, _ = _expand_lidata(body, q + 2)
            s = segs[si]
            s.data[off:off + len(data)] = data
            last = (s, off)
        elif t == 0x9C:  # FIXUPP
            q = 0
            while q < len(body):
                c = body[q]
                if c & 0x80:
                    seg_rel = (c >> 6) & 1
                    kind = (c >> 2) & 0xF
                    loc = ((c & 3) << 8) | body[q + 1]
                    fd = body[q + 2]
                    q += 3
                    if fd & 0x80:
                        fmethod, fidx = frame_threads[(fd >> 4) & 3]
                    else:
                        fmethod, fidx = (fd >> 4) & 7, None
                        if fmethod < 3:
                            fidx, q = _index(body, q)
                    if fd & 0x08:
                        tmethod, tidx = target_threads[fd & 3]
                        tmethod = (tmethod & 3) | (fd & 4)
                    else:
                        tmethod, tidx = fd & 7, None
                        if (tmethod & 3) < 3:
                            tidx, q = _index(body, q)
                        else:
                            tidx = struct.unpack_from("<H", body, q)[0]
                            q += 2
                    disp = 0
                    if not tmethod & 4:
                        disp = struct.unpack_from("<H", body, q)[0]
                        q += 2
                    width = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 2, 13: 2}.get(kind, 2)
                    if last:
                        sg, base = last
                        for i in range(width):
                            if base + loc + i < len(sg.fixed):
                                sg.fixed[base + loc + i] = 1
                        tkind = ("seg", "group", "ext", "frame")[tmethod & 3]
                        if tkind == "seg":
                            target = segs[tidx]
                        elif tkind == "group":
                            target = m.groups[tidx - 1]
                        elif tkind == "ext":
                            target = m.externs[tidx - 1]
                        else:
                            target = tidx
                        sg.fixups.append(Fixup(base + loc, kind, seg_rel, tkind, target, disp,
                                               fmethod, fidx))
                else:  # THREAD subrecord
                    is_frame = c & 0x40
                    method = (c >> 2) & 7
                    num = c & 3
                    q += 1
                    idx = None
                    if is_frame:
                        if method < 3:
                            idx, q = _index(body, q)
                        frame_threads[num] = (method, idx)
                    else:
                        if (method & 3) < 3:
                            idx, q = _index(body, q)
                        else:
                            idx = struct.unpack_from("<H", body, q)[0]
                            q += 2
                        target_threads[num] = (method, idx)
        elif t in (0x8A, 0x8B):
            return m, p


def _skip_comdef_len(b, q):
    v = b[q]
    return q + {0x81: 3, 0x84: 4, 0x88: 5}.get(v, 1)


def _expand_lidata(b, q):
    rep = struct.unpack_from("<H", b, q)[0]
    blk = struct.unpack_from("<H", b, q + 2)[0]
    q += 4
    if blk == 0:
        n = b[q]
        content = b[q + 1:q + 1 + n]
        q += 1 + n
    else:
        content = b""
        for _ in range(blk):
            c, q = _expand_lidata(b, q)
            content += c
    return content * rep, q
