"""Checks TrueCompanions.MOD: container integrity, and that everything its data files point at exists in the game's DATA.PAK (or in the mod).
usage: validate_mod.py <TrueCompanions.MOD> <folder with extracted game data> <file listing DATA.PAK paths>"""
import sys, os, re; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data"))
from tl2fmt import *
from tl2fmt import h as h_
mod, ext, idx = sys.argv[1:4]; bad = 0
def fail(*a):
    global bad; bad += 1; print("  FAIL", *a)
h, files = mod_read(open(mod, "rb").read()); print("container ok:", len(files), "files,", h)
norm = lambda p: p.replace("\\", "/").lower().strip()
have = set()
for l in open(idx, encoding="utf8", errors="replace"):
    m = re.search(r"media/[^\t\r\n]*\.[a-z0-9_]+", l, re.I)
    if m: have.add(re.sub(r"\.(dat|layout|animation|hie|template)(\.(bindat|binlayout))?$", r".\1", norm(m.group(0))))
have |= {norm(f) for f in files}; print(len(have), "known paths")
raw = lambda n: open(os.path.join(ext, "MEDIA", n), "rb").read()
units = unitdata_read(raw("UNITDATA.RAW")); mine = unitdata_read(files["MEDIA/UNITDATA.RAW"]); sk = skills_read(raw("SKILLS.RAW")); msk = skills_read(files["MEDIA/SKILLS.RAW"])
print("sections:", [len(s) for s in (units.values() if isinstance(units, dict) else units)], "skills", len(sk)); print("mine:", repr(mine)[:260]); print("skills:", repr(msk)[:200])
words = set(re.findall(r'[A-Za-z_][A-Za-z_0-9 ]*', open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'build_mod.py'), encoding='utf8').read())) | set('FILE NAME PARTICLE ICON SKILL_ICON SOUND ANIMATION EFFECT UNITTHEME LEVEL EVENT EQUIPMENT AFFIXES AFFIX GRAPH DAMAGE SKILL RESOURCEDIRECTORY MESHFILE'.split())
hn = {h_(w.upper()): w.upper() for w in words}
strings = 0; refs = set(); skills = {}
def walk(n, f, path=""):
    global strings
    me = path + '/' + hn.get(n.name, '?')
    for k, t, v in n.props:
        k = hn.get(k, '#%x' % k)
        if isinstance(v, str) and v:
            strings += 1; yield f, me, k, v
    for c in n.kids: yield from walk(c, f, me)
allv = [x for f in files if f.upper().endswith(".DAT") for x in walk(dat_read(files[f]), f)]
names = {str(x).upper() for s in (units.values() if isinstance(units, dict) else units) for r in s for x in (r if isinstance(r, (tuple, list)) else [r]) if isinstance(x, str)}
sn = {str(x).upper() for r in list(sk) + list(msk) for x in (r if isinstance(r, (tuple, list)) else [r]) if isinstance(x, str)}
kinds = {}
for f, p, k, v in allv:
    K = k.upper(); b = os.path.basename(f)
    if re.match(r"media[/\\]", v, re.I) and re.search(r"\.[a-z]+$", v, re.I):
        kinds.setdefault("file", set()).add(v)
        if norm(v) not in have: fail(b, K, v)
    elif K in ("RESOURCEDIRECTORY",):
        kinds.setdefault("dir", set()).add(v)
        if not any(x.startswith(norm(v).rstrip("/") + "/") for x in have): fail(b, K, v)
    elif "/EQUIPMENT" in p.upper():
        kinds.setdefault("equipment", set()).add(v)
        if v.upper() not in names: fail(b, "equipment", v)
    elif "SKILL" in p.upper() and K in ("NAME", "SKILL") and v.upper().startswith("TC_"):
        kinds.setdefault("skill", set()).add(v)
        if v.upper() not in sn: fail(b, "skill", v)
    else: kinds.setdefault("other", set()).add((K, v))
for k in ("file", "dir", "equipment", "skill"): print(k, "references:", len(kinds.get(k, ())))
print("other values:", sorted({"%s=%s" % x for x in kinds["other"] if x[0] not in ("NAME", "DISPLAYNAME", "DESCRIPTION", "ORIGIN")})[:140])
print("%d string values, %d problems" % (strings, bad)); sys.exit(bad > 0)
