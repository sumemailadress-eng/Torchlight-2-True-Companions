"""Torchlight II file formats: binary DAT, UNITDATA/SKILLS RAW, PAK+MAN, .MOD (read and write)."""
import struct, zlib, time

def h(s):
    x = len(s)
    for c in s: x = ((x >> 27) ^ ((x << 5) & 0xffffffff) ^ ord(c)) & 0xffffffff
    return x

INT, FLOAT, DOUBLE, UINT, STR, BOOL, I64, TRANS = 1, 2, 3, 4, 5, 6, 7, 8

class Node:
    def __init__(s, name, props=(), kids=()):
        s.name = h(name) if isinstance(name, str) else name
        s.props, s.kids = [], list(kids)
        for p in props: s.add(*p)
    def add(s, key, typ, val):
        s.props.append((h(key) if isinstance(key, str) else key, typ, val)); return s
    def get(s, key, dflt=None):
        k = h(key) if isinstance(key, str) else key
        for a, t, v in s.props:
            if a == k: return v
        return dflt
    def drop(s, *keys):
        ks = {h(k) if isinstance(k, str) else k for k in keys}
        s.props = [p for p in s.props if p[0] not in ks]; return s
    def set(s, key, typ, val):
        k = h(key) if isinstance(key, str) else key
        for i, p in enumerate(s.props):
            if p[0] == k: s.props[i] = (k, typ, val); return s
        return s.add(k, typ, val)
    def child(s, name):
        k = h(name) if isinstance(name, str) else name
        return next((c for c in s.kids if c.name == k), None)
    def copy(s):
        n = Node(s.name); n.props = list(s.props); n.kids = [c.copy() for c in s.kids]; return n
    def __eq__(s, o): return s.name == o.name and s.props == o.props and s.kids == o.kids

def dat_read(b):
    ver, n = struct.unpack_from("<II", b, 0); o = 8; S = {}
    assert ver == 2, ver
    for _ in range(n):
        i, l = struct.unpack_from("<IH", b, o); o += 6; S[i] = b[o:o+2*l].decode("utf-16le", "surrogatepass"); o += 2*l
    def node(o):
        nm, c = struct.unpack_from("<II", b, o); o += 8; r = Node(nm)
        for _ in range(c):
            k, t = struct.unpack_from("<II", b, o); o += 8
            if t in (STR, TRANS): v = S[struct.unpack_from("<I", b, o)[0]] if struct.unpack_from("<I", b, o)[0] in S else None; o += 4
            elif t == I64: v, = struct.unpack_from("<q", b, o); o += 8
            elif t == DOUBLE: v = b[o:o+8]; o += 8
            elif t == FLOAT: v = b[o:o+4]; o += 4            # kept raw: exact round trips
            elif t == INT: v, = struct.unpack_from("<i", b, o); o += 4
            else: v, = struct.unpack_from("<I", b, o); o += 4
            r.props.append((k, t, v))
        c, = struct.unpack_from("<I", b, o); o += 4
        for _ in range(c): x, o = node(o); r.kids.append(x)
        return r, o
    r, o = node(o)
    assert o == len(b), "trailing bytes in DAT"
    return r

def dat_write(root):
    ids = {}; body = bytearray()
    def sid(v):
        if v not in ids: ids[v] = len(ids) + 1
        return ids[v]
    def node(n):
        body.extend(struct.pack("<II", n.name, len(n.props)))
        for k, t, v in n.props:
            body.extend(struct.pack("<II", k, t))
            if t in (STR, TRANS): body.extend(struct.pack("<I", 0 if v is None else sid(v)))
            elif t == I64: body.extend(struct.pack("<q", v))
            elif t in (FLOAT, DOUBLE): body.extend(v if isinstance(v, bytes) else struct.pack("<f" if t == FLOAT else "<d", v))
            elif t == INT: body.extend(struct.pack("<i", v))
            elif t == BOOL: body.extend(struct.pack("<I", int(v)))
            else: body.extend(struct.pack("<I", v))
        body.extend(struct.pack("<I", len(n.kids)))
        for c in n.kids: node(c)
    node(root)
    out = bytearray(struct.pack("<II", 2, len(ids)))
    for v, i in ids.items():
        e = v.encode("utf-16le", "surrogatepass"); out += struct.pack("<IH", i, len(e)//2) + e
    return bytes(out + body)

def ws(s): e = s.encode("utf-16le"); return struct.pack("<H", len(e)//2) + e
def rws(b, o):
    l, = struct.unpack_from("<H", b, o); return b[o+2:o+2+2*l].decode("utf-16le"), o+2+2*l

def unitdata_write(items=(), monsters=(), players=(), props=()):
    out = b""
    for sec in (items, monsters, players, props):
        out += struct.pack("<I", len(sec))
        for guid, name, path, flag, five, ut in sec:
            out += struct.pack("<q", guid) + ws(name) + ws(path) + struct.pack("<B5i", flag, *five) + ws(ut)
    return out
def unitdata_read(b):
    o = 0; R = []
    for _ in range(4):
        n, = struct.unpack_from("<I", b, o); o += 4; L = []
        for _ in range(n):
            g, = struct.unpack_from("<q", b, o); o += 8
            nm, o = rws(b, o); p, o = rws(b, o); f, *five = struct.unpack_from("<B5i", b, o); o += 21
            ut, o = rws(b, o); L.append((g, nm, p, f, tuple(five), ut))
        R.append(L)
    assert o == len(b); return R
def skills_write(sk): return struct.pack("<I", len(sk)) + b"".join(ws(n) + ws(p) + struct.pack("<q", g) for n, p, g in sk)
def skills_read(b):
    n, = struct.unpack_from("<I", b, 0); o = 4; L = []
    for _ in range(n):
        nm, o = rws(b, o); p, o = rws(b, o); g, = struct.unpack_from("<q", b, o); o += 8; L.append((nm, p, g))
    assert o == len(b); return L

def pakhash(buf):
    M = 0xffffffff; size = len(buf)
    rnd = lambda seed, lo, hi: ((seed * 0x29777b41) & M) % (hi - lo + 1) + lo
    sb = lambda o: buf[o] - 256 if buf[o] > 127 else buf[o]
    step = max(2, size // rnd(size, 0x19, 0x4b)); x = size; p = 8
    while p < size: x = (x * 33 + sb(p)) & M; p += step
    return (x * 33 + sb(size - 1)) & M

TYPES = {"DAT": 0, "TEMPLATE": 0, "LAYOUT": 1, "PNG": 5, "RAW": 9}

def mod_write(path, files, guid, title, author, desc, version=1, website="", download=""):
    """files: {"MEDIA/UNITS/.../X.DAT": bytes}"""
    now = int((time.time() + 11644473600) * 10**7)
    pak = bytearray(struct.pack("<II", 0, 0)); info = {}; mx = 0
    for p, data in sorted(files.items()):
        z = zlib.compress(data, 9); mx = max(mx, len(data), len(z))
        if len(z) >= len(data): z, stored = data, True
        else: stored = False
        info[p] = (zlib.crc32(data), len(pak), len(data))
        pak += struct.pack("<II", len(data), 0 if stored else len(z)) + z
    struct.pack_into("<I", pak, 0, mx); struct.pack_into("<I", pak, 4, pakhash(pak))
    dirs = {"MEDIA/": []}
    for p in info:
        parts = p.split("/"); cur = parts[0] + "/"
        for d in parts[1:-1]:
            nxt = cur + d + "/"
            if nxt not in dirs: dirs[nxt] = []; dirs[cur].append((d + "/", None))
            cur = nxt
        dirs[cur].append((parts[-1], p))
    total = sum(len(v) for v in dirs.values())
    man = bytearray(struct.pack("<HI", 2, struct.unpack_from("<I", pak, 4)[0]) + ws("MEDIA/") + struct.pack("<II", total, len(dirs)))
    for d in sorted(dirs):
        man += ws(d) + struct.pack("<I", len(dirs[d]))
        for name, p in sorted(dirs[d]):
            if p is None: man += struct.pack("<IB", 0, 7) + ws(name) + struct.pack("<IIQ", 0, 0, 0)
            else:
                crc, off, size = info[p]
                man += struct.pack("<IB", crc, TYPES[p.rsplit(".", 1)[1]]) + ws(name) + struct.pack("<IIQ", off, size, now)
    texts = b"".join(ws(s) for s in (title, author, desc, website, download))
    tail = struct.pack("<qIqH", guid, 0, 0, 0) + struct.pack("<H", 0) + struct.pack("<H", 0)
    hl = 2 + 2 + 8 + 8 + len(texts) + len(tail)
    head = struct.pack("<HH4HII", 4, version, 0, 0, 27, 1, hl, hl + len(pak)) + texts + tail
    assert len(head) == hl
    open(path, "wb").write(head + pak + man)

def mod_read(b):
    """Independent reader used by the validator. Returns (header dict, {path: bytes})."""
    fmt, ver, a, c, d, e, op, om = struct.unpack_from("<HH4HII", b, 0); o = 20; T = []
    for _ in range(5): s, o = rws(b, o); T.append(s)
    guid, flags, req, nreq = struct.unpack_from("<qIqH", b, o); o += 22; assert nreq == 0 and req == 0
    ndel, = struct.unpack_from("<H", b, o)
    pak = b[op:om]; assert struct.unpack_from("<I", pak, 4)[0] == pakhash(pak), "PAK hash"
    mv, mh = struct.unpack_from("<HI", b, om); o = om + 6; root, o = rws(b, o)
    nf, nd = struct.unpack_from("<II", b, o); o += 8; F = {}; seen = 0; listed = set(); D = set()
    for _ in range(nd):
        dn, o = rws(b, o); D.add(dn); n, = struct.unpack_from("<I", b, o); o += 4
        for _ in range(n):
            seen += 1; crc, ty = struct.unpack_from("<IB", b, o); o += 5; nm, o = rws(b, o)
            off, size, ft = struct.unpack_from("<IIQ", b, o); o += 16
            if ty == 7: assert nm.endswith("/"); listed.add(dn + nm); continue
            us, cs = struct.unpack_from("<II", pak, off); data = pak[off+8:off+8+(cs or us)]
            if cs: data = zlib.decompress(data)
            assert len(data) == us == size and zlib.crc32(data) == crc, nm
            F[dn + nm] = data
    assert o == len(b) and seen == nf and D == listed | {root}, "MAN layout"
    return dict(format=fmt, version=ver, game=(e, d, c, a), offPak=op, offMan=om, title=T[0], author=T[1], desc=T[2], guid=guid, flags=flags, deleted=ndel), F
