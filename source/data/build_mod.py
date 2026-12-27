"""Builds TrueCompanions.MOD.  usage: build_mod.py <extracted MEDIA parent dir> <out.MOD>
The first argument is a folder holding MEDIA/... extracted from the game's own DATA.PAK."""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tl2fmt as T
from tl2fmt import Node, INT, FLOAT, STR, BOOL, I64, TRANS
SRC, OUT = sys.argv[1], sys.argv[2]
src = lambda p: T.dat_read(open(os.path.join(SRC, p.replace("\\", "/").upper()), "rb").read())
skillpath = {n.upper(): p for n, p, g in T.skills_read(open(SRC + "/MEDIA/SKILLS.RAW", "rb").read())}
MOD_GUID = 0x5472756543000001
guid = lambda tag: int.from_bytes(__import__("hashlib").sha256(("TrueCompanions/" + tag).encode()).digest()[:8], "little") & 0x7fffffffffffffff | 1

files, skills, units = {}, [], []

# ---------------------------------------------------------------- skills
# Real player skills, re-issued without mana, rank and weapon-in-hand requirements. Damage percentages stay
# relative to the companion's own level-scaled damage, so one rank is right at every level.
DROP = ("DISPLAYNAME BASE_DESCRIPTION TIER1_DESCRIPTION TIER2_DESCRIPTION TIER3_DESCRIPTION DESCRIPTION SKILL_ICON "
        "SKILL_ICON_INACTIVE REQUIREMENT_DESCRIPTION REQUIREMENT_GRAPH MANA_COST_GRAPH MANA_GRAPH_SCALE MANACOST MAX_INVEST_LEVEL "
        "DUELWIELD_REQUIRED CAN_ATTACK_FALLBACK MONSTERCOOLDOWNMS COOLDOWNMS NAME UNIQUE_GUID CHANCE CAN_BE_SILENCED").split()
def skill(base, new, cooldown, rank=1, extra=()):
    n = src(skillpath[base.upper()]).copy(); n.drop(*DROP)
    lv = n.child("LEVEL%d" % rank) or n.child("LEVEL1"); lv.name = T.h("LEVEL1")
    lv.drop("MANACOST", "MANACOSTOT", "DESCRIPTION", "LEVEL_REQUIRED", "REQUIREMENT_GRAPH")
    n.kids = [lv]
    n.props.insert(0, (T.h("NAME"), STR, new))
    n.add("UNIQUE_GUID", I64, guid("skill/" + new)); n.set("LEVEL_REQUIRED", INT, 0)
    n.add("COOLDOWNMS", INT, cooldown); n.add("MONSTERCOOLDOWNMS", INT, cooldown); n.add("CHANCE", INT, 100)
    for k, t, v in extra: n.set(k, t, v)
    p = "MEDIA/SKILLS/TRUECOMPANIONS/%s.DAT" % new
    files[p] = T.dat_write(n); skills.append((new, p, guid("skill/" + new)))
    return new

# ---------------------------------------------------------------- companions
def companion(key, display, cls, sex, wear, weapons, ai, ranged, hp, dmg, armor, scale, sk, icon, voice):
    look = src("MEDIA/UNITS/PLAYERS/%s/HUM_%s.DAT" % (cls, sex))
    F = lambda k, v: n.add(k, FLOAT, float(v)); I = lambda k, v: n.add(k, INT, v)
    S = lambda k, v: n.add(k, STR, v); Bo = lambda k, v: n.add(k, BOOL, v)
    n = Node("UNIT")
    S("UNITTYPE", "MONSTER"); S("NAME", key); n.add("DISPLAYNAME", TRANS, display); n.add("UNIT_GUID", I64, guid("unit/" + key))
    S("RESOURCEDIRECTORY", "media/models/PCs/Hum_%s/" % sex); S("MESHFILE", "Hum_" + sex); S("ALIGNMENT", "GOOD")
    Bo("WARDROBE", True); S("WARDROBE_BASE", look.get("WARDROBE_BASE"))
    S("ICON", icon); S("ICONLIT", icon.replace("icon", "iconhover")); S("ICONSELECTED", icon.replace("icon", "iconselected"))
    I("RARITY", 0); I("LEVEL", 1); I("MINLEVEL", 1); I("MAXLEVEL", 999)
    F("MINHP", hp); F("MAXHP", hp); S("HEALTH_GRAPH", "Health_Minion_byLevel")
    I("MINDAMAGE", dmg - 15); I("MAXDAMAGE", dmg + 15); I("DAMAGE_PHYSICAL", 100); S("DAMAGE_GRAPH", "Damage_Minion_byLevel")
    Bo("USEWEAPONDAMAGE", False)
    I("ARMOR", armor); S("ARMOR_GRAPH", "Armor_Minion_byLevel")
    for e in ("FIRE", "ICE", "ELECTRIC", "POISON"): I("ARMOR_" + e, armor)
    F("WALKINGSPEED", 3.5); F("RUNNINGSPEED", 10.5); F("RUN_ANIM_MULT", 1.1666); Bo("CANMATCHSPEED", True)
    n.add(0x5797cafc, FLOAT, 100.0)            # present on every pet and ally in the base game
    F("TURN_RATE", 6.0); F("REACH_BONUS", 1.0); F("SCALE", scale); F("WEAPON_SCALE", scale); F("SHIELD_SCALE", scale)
    F("NEAR_WALK_RADIUS", 0.0); F("VIEW_ANGLE", 360.0); F("SIGHT_RADIUS", 18.0 if ranged else 14.0)
    F("FOLLOW_RADIUS", 25.0); F("MOTION_RADIUS", 7.0); F("DAMAGE_REACT_RADIUS", 15.0)
    S("AITYPE", ai)
    Bo("INVINCIBLE", True)                      # like the player's own pet: drops to 1 HP and flees, never dies
    Bo("SPAWNGOLD", False); I("MAXIMUM_PET_INSTANCES", 1); Bo("NEVER_HIDE_UI", True); Bo("SHOW_CHAMPION_THEME", False)
    Bo("SOFTBLEND", False)
    S("PARTICLE_GETHIT", "media/particles/monsters/player/hit.layout")
    S("PARTICLE_TELEPORT", "MEDIA/PARTICLES/EVENTS/PLAYERTELEPORT.LAYOUT")
    S("PARTICLE_DESUMMON", "MEDIA/PARTICLES/EVENTS/PLAYERTRANSFORM.LAYOUT")
    for k in ("STEP_SOUND", "STEP_SOUNDSTONE", "STEP_SOUNDWOOD", "EFFORT_SOUND", "EFFORT_HEAVY_SOUND", "EFFORT_LIGHT_SOUND", "MISS_SOUND", "STRIKE_SOUND", 0x1ea7ca05):
        v = look.get(k)
        if v: S(k, v)
    inv = Node("INVENTORY")
    for c in ("Body", "PLAYER_BAG_ARMS", "PLAYER_BAG_CONSUMABLES", "PLAYER_BAG_SPELLS", "Pointer"): inv.add("CONTAINER", STR, c)
    eq = Node("EQUIPMENT", [(slot, STR, w) for slot, w in weapons])
    n.kids += [inv, eq]
    for nm, lvl, odds, chance in sk:
        n.kids.append(Node("SKILL", [("NAME", STR, nm), ("LEVEL", INT, 1), ("LEVEL_REQUIRED", INT, lvl), ("CAST_ODDS", INT, odds), ("CHANCE", INT, chance), ("CANCEL_CHANCE", INT, 0)]))
    for g in ("BONE_MODIFIERS", "ANIMATION_ALTS"):
        if look.child(g): n.kids.append(look.child(g).copy())
    wf = look.child("WARDROBE_FEATURES").copy()
    for ty, v in wear:
        opts = [c.get("VALUE") for c in look.child("WARDROBE_FEATUREOPTIONS").kids if c.get("TYPE") == ty]
        assert v in opts, (key, ty, v, opts)
        wf.kids = [c for c in wf.kids if c.get("TYPE") != ty]
        f = look.child("WARDROBE_FEATUREOPTIONS").kids[0].copy()
        f.set("TYPE", STR, ty); vt = next(t for k, t, _ in f.props if k == T.h("VALUE")); f.set("VALUE", vt, v); wf.kids.append(f)
    n.kids.append(wf)
    p = "MEDIA/UNITS/MONSTERS/TRUECOMPANIONS/%s.DAT" % key
    files[p] = T.dat_write(n); units.append((guid("unit/" + key), key, p, 0, (1, 1, 999, 0, 0), "MONSTER"))

HEAL = skill("HEAL ALL FOR PET", "TC_MENDINGLIGHT", 22000)
companion("TC_KORRIN", "Korrin", "BERSERKER", "M", [("HAIR", 33), ("FACE", 12032), ("HAIRCOLOR", 1202)],
    [("RIGHTHAND", "FIST_N00"), ("LEFTHAND", "FIST_N00")], "NORMAL", False, 135.0, 105, 110, 1.1, [
    (skill("EVISCERATE", "TC_EVISCERATE", 1500), 1, 20, 70), (skill("HOWL", "TC_HOWL", 14000), 3, 10, 60),
    (skill("SHADOWLEAP", "TC_SHADOWLEAP", 7000), 5, 15, 70), (skill("WOLFSTRIKE", "TC_WOLFSTRIKE", 6000), 9, 15, 70),
    (skill("BIGSTRIKE", "TC_RAZE", 5000), 14, 15, 60), (skill("BERSERKERAOESLASH", "TC_RAMPAGE", 9000), 21, 12, 60),
    (skill("BATTLERAGE", "TC_BATTLERAGE", 60000), 28, 8, 50)], "berserkericonmale", "BM")
companion("TC_LYRA", "Lyra", "ARBITER", "F", [("HAIR", 143), ("FACE", 12124), ("HAIRCOLOR", 1103)],
    [("RIGHTHAND", "STAFF_N00")], "RANGEDCASTER", True, 85.0, 105, 75, 1.0, [
    (skill("PRISMATIC BOLT", "TC_PRISMATICBOLT", 1200), 1, 20, 80), (HEAL, 1, 10, 100),
    (skill("ICE BLAST", "TC_ICEBLAST", 3500), 4, 15, 70), (skill("FIREBOMB", "TC_FIREBOMB", 6000), 8, 15, 65),
    (skill("FROSTBITE", "TC_FROSTBITE", 11000), 14, 12, 60), (skill("SHOCKBOLTS", "TC_SHOCKBOLTS", 4500), 21, 15, 70)],
    "arbitericonfemale", "EMF")
companion("TC_BRANDT", "Brandt", "ENGINEER", "M", [("HAIR", 17), ("FACE", 12013), ("HAIRCOLOR", 1020)],
    [("RIGHTHAND", "GREATHAMMER_N00")], "DEFENDER", False, 170.0, 100, 145, 1.05, [
    (skill("EMBER HAMMER", "TC_EMBERHAMMER", 1800), 1, 20, 70), (skill("SEISMIC SLAM", "TC_SEISMICSLAM", 5500), 4, 15, 70),
    (skill("FLAME HAMMER", "TC_FLAMEHAMMER", 4000), 8, 15, 65), (skill("FORCEFIELD", "TC_FORCEFIELD", 25000), 6, 10, 70),
    (skill("TREMOR", "TC_TREMOR", 12000), 18, 12, 60)], "engineericonmale", "EM")
companion("TC_VESSA", "Vessa", "WANDERER", "F", [("HAIR", 122), ("FACE", 12122), ("HAIRCOLOR", 1031)],
    [("RIGHTHAND", "BOW_N01")], "RANGEDCASTER", True, 95.0, 110, 85, 1.0, [
    (skill("GLAIVE THROW", "TC_GLAIVETHROW", 2500), 1, 18, 70), (skill("DART FAN", "TC_DARTFAN", 6000), 5, 15, 65),
    (skill("EXPLODING GLAIVE", "TC_EXPLODINGGLAIVE", 5000), 10, 15, 65), (skill("POISONARROWS", "TC_VENOMOUSHAIL", 13000), 17, 12, 60)],
    "wanderericonfemale", "WF")

files["MEDIA/UNITDATA.RAW"] = T.unitdata_write(monsters=units)
files["MEDIA/SKILLS.RAW"] = T.skills_write(skills)
T.mod_write(OUT, files, MOD_GUID, "True Companions", "Built with Claude",
    "Four adventurers who travel with you: Korrin the Berserker, Lyra the Embermage, Brandt the Engineer and Vessa the Outlander. "
    "Needs the True Companions plugin (Plugin_Companions.dll) for commands, exploration, looting, trading and the in-game chat window.", version=1)
print(OUT, os.path.getsize(OUT), "bytes;", len(units), "companions,", len(skills), "skills")
