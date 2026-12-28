// True Companions - what the four companions decide to do. The engine's monster AI does the fighting and casting;
// this file decides who follows, who scouts, who picks up what, and what they say about it.
#include "plugin.h"
using namespace eng; using namespace brain;

Companion g_c[NUM]; std::deque<ChatLine> g_chat; double g_now = 0; LootRule g_loot = LOOT_MAGIC;
static Explorer g_map; static Obj* g_level = nullptr; static double g_levelSince = 0, g_nextPlan = 0, g_lowHpSaid = -99, g_nextLootScan = 0; static bool g_greeted = false;
static std::vector<Obj*> g_seenRare, g_seenChest; static unsigned g_rng = 12345;
static unsigned rnd() { g_rng = g_rng * 1664525u + 1013904223u; return g_rng >> 8; }
static P2 p2(Vec3 v) { return {v.x, v.z}; }
static float d2(Obj* a, Obj* b) { return dist(p2(pos(a)), p2(pos(b))); }

std::wstring widen(const std::string& s) { int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0); std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n); return w; }
std::string narrow(const std::wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0, 0, 0); std::string w(n, 0); WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n, 0, 0); return w; }

static void chat(const std::wstring& s, unsigned c) { g_chat.push_back({s, c, g_now}); while (g_chat.size() > 80) g_chat.pop_front(); }
void sys(const std::wstring& s, unsigned c) { chat(s, c); }
void say(int i, const std::wstring& s, bool toChat) {
    g_c[i].lastSpoke = g_now; if (toChat) chat(std::wstring(persona(i).name) + L": " + s, persona(i).colour);
    if (g_set.overhead && g_c[i].ch) floatText(g_c[i].ch, s.c_str(), persona(i).colour);
}
void sayLine(int i, Say s, bool toChat) { say(i, line(i, s, rnd()), toChat); }
static void sayEvent(int i, Event e) { say(i, eventLine(i, e, rnd())); }
bool down(int i) { return g_c[i].ch && g_c[i].downUntil > 0; }
static void bark(int i, Say s) { if (g_set.barks && g_now - g_c[i].lastSpoke > 9) sayLine(i, s, false); }

static DWORD g_lastTick;                                          // no player update for a while: loading or paused, so touch nothing
bool inGame() { if (GetTickCount() - g_lastTick > 700) return false; Obj* p = player(); return p && level(p) && level(p) == g_level; }
int companionIndex(Obj* ch) { for (int i = 0; i < NUM; i++) if (g_c[i].ch == ch && ch) return i; return -1; }

ItemInfo info(Obj* it) {
    ItemInfo f = {}; f.gold = isType(it, TY_GOLD); f.potion = isType(it, TY_POTION); f.quest = isType(it, TY_QUEST) || isType(it, TY_LEVELITEM);
    f.equip = isType(it, TY_EQUIPPABLE) && !isType(it, TY_PETONLY); f.magic = isType(it, TY_MAGIC); f.unique = isType(it, TY_UNIQUE); f.legendary = isType(it, TY_LEGENDARY);
    f.socketable = isType(it, TY_SOCKETABLE); f.spell = isType(it, TY_SPELL); return f;
}

// ------------------------------------------------------------------ gear
static int gearClass(Obj* it, int who) {                            // 0 = this companion has no use for it
    static const int armour[] = {TY_HELMET, TY_CHEST, TY_BOOTS, TY_BELT, TY_SHOULDER, TY_GLOVES, TY_PANTS, TY_NECKLACE, TY_RING};
    for (int t : armour) if (isType(it, t)) return t;
    switch (who) {                                                  // weapons that fit each companion's fighting animations and skills
        case 0: return isType(it, TY_FIST) ? TY_WEAPON : 0;
        case 1: return isType(it, TY_STAFF) ? TY_WEAPON : 0;
        case 2: return isType(it, TY_2HMACE) || isType(it, TY_2HAXE) || isType(it, TY_2HSWORD) ? TY_WEAPON : 0;
        case 3: return isType(it, TY_BOW) || isType(it, TY_CROSSBOW) ? TY_WEAPON : 0;
    }
    return 0;
}
static bool worn(Obj* ch, Obj* item) { std::vector<SlotRef> v; items(ch, v); for (auto& s : v) if (s.item == item) return s.container == C_BODY; return false; }
static float weaponDamage(Obj* w, float* share = nullptr) { float t = 0; for (int k = 0; k < 6; k++) { float d = (float)std::max(0, T<int>(F_WeaponMaxDamage, w, k)); if (share) share[k] += d; t += d; } return t; }
static float worth(Obj* it) { return isType(it, TY_WEAPON) ? weaponDamage(it) + 1 : (float)value(it); }     // weapons are judged by damage, the rest by value
// Makes the weapon in hand count. A companion's natural damage already grows with level; it is scaled by how good the weapon is for that level and
// dealt in the weapon's own damage types. What was written is remembered, so a fresh set of numbers from the engine is recognised as a new baseline.
struct Baseline { int natural[14], written[14]; bool have; }; static Baseline g_base[NUM];
static void applyWeapon(int i) {
    Obj* ch = g_c[i].ch; int* a = naturalAttack(ch); if (!a) return; Baseline& b = g_base[i];
    if (!b.have || memcmp(a, b.written, sizeof b.written)) { memcpy(b.natural, a, sizeof b.natural); b.have = true; }
    std::vector<SlotRef> v; items(ch, v); float share[7] = {}, total = 0; int n = 0; for (auto& s : v) if (s.container == C_BODY && isType(s.item, TY_WEAPON)) { total += weaponDamage(s.item, share); n++; }
    static const float speed[NUM] = {0.8f, 1.0f, 1.2f, 1.0f}; float f = n ? weaponFactor(total / n, lvl(ch), speed[i]) : 0.6f; g_c[i].weapon = f; float hi = 0, lo = 0; for (int k = 0; k < 6; k++) { hi += std::max(0, b.natural[k]); lo += std::max(0, b.natural[7 + k]); }
    int out[14]; memcpy(out, b.natural, sizeof out);
    for (int k = 0; k < 6; k++) { float h = total > 0 ? share[k] / total * hi : (float)std::max(0, b.natural[k]), l = total > 0 ? share[k] / total * lo : (float)std::max(0, b.natural[7 + k]); if (total > 0 || b.natural[k] > 0) { out[k] = (int)(h * f + .5f); out[7 + k] = (int)(l * f + .5f); } }
    memcpy(a, out, sizeof out); memcpy(b.written, out, sizeof out);
}
static int upgradeGear(int i, bool speak) {                         // swaps in anything clearly better from the companion's own bag
    Obj* ch = g_c[i].ch; Obj* inv = inventory(ch); int done = 0; if (!inv) return 0;
    std::vector<SlotRef> v; items(ch, v); std::wstring name;
    for (auto& s : v) {
        if (s.container != C_ARMS) continue; int k = gearClass(s.item, i); if (!k || info(s.item).quest) continue;
        std::vector<SlotRef> now; items(ch, now); Obj* worst = nullptr; int n = 0;
        for (auto& w : now) if (w.container == C_BODY && gearClass(w.item, i) == k) { n++; if (!worst || worth(w.item) < worth(worst)) worst = w.item; }
        int room = (k == TY_RING || (k == TY_WEAPON && i == 0)) ? 2 : 1;
        if (n < room) worst = nullptr; else if (worth(s.item) <= worth(worst) * 1.1f) continue;
        if (worst) T<int>(F_InvRemoveItem, inv, worst);
        T<int>(F_InvRemoveItem, inv, s.item);
        bool in = T<Obj*>(F_InvAddItem, inv, s.item, 1, 1) != nullptr;
        if (in && worn(ch, s.item)) { if (worst) T<Obj*>(F_InvAddItem, inv, worst, 0, 1); done++; name = itemName(s.item); continue; }
        if (in) T<int>(F_InvRemoveItem, inv, s.item);               // requirements not met: put everything back as it was
        if (worst) T<Obj*>(F_InvAddItem, inv, worst, 1, 1);
        T<Obj*>(F_InvAddItem, inv, s.item, 0, 1);
    }
    if (done) g_c[i].nextWeapon = 0;
    if (done && speak) say(i, std::wstring(line(i, S_UPGRADE, rnd())) + L" (" + name + L")");
    return done;
}
void sellJunk(int i, bool speak) {
    Obj *ch = g_c[i].ch, *pl = player(); if (!ch || !pl) return; Obj* lv = level(ch); std::vector<SlotRef> v; items(ch, v); int n = 0, gold = 0;
    for (auto& s : v) {
        if (s.container != C_ARMS || !sellable(info(s.item))) continue;
        int g = sellValue(s.item); Vec3 p = pos(ch); T<int>(F_InvRemoveItem, inventory(ch), s.item);
        T<int>(F_LevelAddItem, lv, s.item, &p, 0); T<int>(F_LevelDestroyItem, lv, s.item); gold += g; n++;
    }
    if (gold) T<int>(F_AddGold, pl, gold);
    if (speak) say(i, n ? L"Sold " + std::to_wstring(n) + (n == 1 ? L" item for " : L" items for ") + std::to_wstring(gold) + L" gold. It's all yours." : L"Nothing in my bag worth selling.");
}
void takeAll(int i) {
    Obj *ch = g_c[i].ch, *pl = player(); if (!ch || !pl) return; std::vector<SlotRef> v; items(ch, v); int n = 0; bool full = false;
    for (auto& s : v) if (s.container != C_BODY) { if (give(ch, pl, s.item, false)) n++; else full = true; }
    say(i, full ? L"Your bag is full. I kept the rest." : n ? L"Here, that's everything I was carrying." : L"My bag's empty.");
}
void tradeMove(int i, Obj* item, bool toCompanion) {
    Obj *ch = g_c[i].ch, *pl = player(); if (!ch || !pl) return; std::vector<SlotRef> v; items(toCompanion ? pl : ch, v);
    bool ok = false; for (auto& s : v) if (s.item == item && (!toCompanion || s.container != C_BODY)) ok = true;  // the item may have gone since the panel was drawn
    if (!ok) return;
    if (toCompanion && info(item).quest) { sys(L"Quest items stay with you."); return; }
    std::wstring n = itemName(item);
    if (!give(toCompanion ? pl : ch, toCompanion ? ch : pl, item, false)) { sys(toCompanion ? L"Their bag is full." : L"Your bag is full."); return; }
    if (toCompanion) { if (!(g_set.autoEquip && upgradeGear(i, true))) sayLine(i, S_GIFT); } else sys(L"You take " + n + L" from " + persona(i).name + L".");
}

// ------------------------------------------------------------------ party membership
static const int AI_DUMMY = 6, AI_TYPE[NUM] = {0, 3, 2, 3};          // the engine's own AITYPE numbers; must match AITYPE in data/build_mod.py. It is saved with the game, so a companion can come back from a save still set to DUMMY.
static void standUp(int i, bool animate) {                          // undoes everything goDown changed; also run on anyone who arrives from another area
    Obj* ch = g_c[i].ch; if (at<int>(ch, 0x318) == AI_DUMMY) at<int>(ch, 0x318) = AI_TYPE[i];
    at<u8>(ch, 0x6ab) = 1; if (hp(ch) <= maxHp(ch) * 0.02f) at<float>(ch, 0x560) = maxHp(ch) * 0.5f;
    if (animate) { setState(ch, ST_IDLE); playAnim(ch, "IDLE", true); } g_c[i].downUntil = 0; g_c[i].rescue = 0;
}
static void goDown(int i) {                                         // collapses and stays there: no thinking, no walking animation, not a target
    Companion& c = g_c[i]; Obj* ch = c.ch; stop(ch); setTarget(ch, nullptr); setState(ch, ST_IDLE); at<u8>(ch, 0x6ab) = 0; at<int>(ch, 0x318) = AI_DUMMY; playAnim(ch, "DIE", false);
    c.downUntil = g_now + 60; c.rescue = 0; c.lootItem = c.chest = nullptr; c.hasGoal = false; c.helping = -1; c.orderUntil = 0;
    eachCharacter(level(ch), [&](Obj* o) { if (target(o) == ch && isType(o, TY_MONSTER) && companionIndex(o) < 0) setTarget(o, nullptr); return true; });
}
static void scanPets(Obj* pl) {
    Obj* found[NUM] = {}; Obj** a = at<Obj**>(pl, 0x72c); u32 n = at<u32>(pl, 0x738); Obj* lv = level(pl);
    if (a && n < 256) for (u32 k = 0; k < n; k++) if (a[k]) { const wchar_t* u = unitName(a[k]); if (u) for (int i = 0; i < NUM; i++) if (!_wcsicmp(u, persona(i).unit) && !at<u8>(a[k], 0x18c)) found[i] = a[k]; }
    for (int i = 0; i < NUM; i++) {
        Companion& c = g_c[i];
        if (found[i] && level(found[i]) != lv) found[i] = nullptr;   // still travelling between areas
        if (found[i] != c.ch) { bool wanted = c.wanted; Mode m = c.mode; bool ps = c.passive; double sp = c.lastSpoke; c = Companion(); c.wanted = wanted || found[i]; c.mode = m; c.passive = ps; c.lastSpoke = sp; c.ch = found[i];
            if (c.ch) { standUp(i, false); T<int>(F_SetPathLimit, c.ch, 6000); c.anchor = pos(c.ch); c.lastPos = p2(c.anchor); } }
        if (c.ch) c.missingSince = 0;
        else if (c.wanted) { if (!c.missingSince) c.missingSince = g_now; if (g_now - c.missingSince > 6 && g_now - g_levelSince > 6) { c.missingSince = g_now + 20; Obj* s = spawnPet(pl, lv, persona(i).unit); logf("%s was no longer in the party (%u pets) and was called back: %p", persona(i).key, n, s); } }
    }
}
static void recruit(int i) {
    Obj* pl = player(); Companion& c = g_c[i]; if (c.ch) { say(i, L"I'm already with you."); return; }
    Obj* s = spawnPet(pl, level(pl), persona(i).unit); logf("recruit %s -> %p", persona(i).key, s);
    if (!s) { sys(std::wstring(L"Could not call ") + persona(i).name + L". Is the True Companions mod switched on in the mod launcher for this character?", 0xFFFF7070); return; }
    setLevel(s, lvl(pl)); c = Companion(); c.wanted = true; scanPets(pl);
    if (g_c[i].ch) sayLine(i, S_JOIN);
}
static void dismiss(int i, bool fallen = false) {
    Companion& c = g_c[i]; if (!c.ch) return; if (fallen) sayEvent(i, E_FALLEN); else sayLine(i, S_LEAVE); Obj *ch = c.ch, *lv = level(ch); std::vector<SlotRef> v; items(ch, v);
    for (auto& s : v) if (value(s.item) > 0) { Vec3 p = pos(ch), o; if (!openPos(lv, p, o)) o = p; T<int>(F_InvRemoveItem, inventory(ch), s.item); T<int>(F_LevelAddItem, lv, s.item, &o, 1); }
    T<int>(F_RemovePet, player(), ch); at<u8>(ch, 0x18c) = 1; c = Companion();
}

// ------------------------------------------------------------------ orders
static void setMode(int i, Mode m) { Companion& c = g_c[i]; c.mode = m; c.hasGoal = false; c.lootItem = c.chest = nullptr; c.helping = -1; c.anchor = pos(c.ch); c.exploreFails = 0; c.scoutWait = 0; if (m == M_FOLLOW) c.farSince = 0; }
static void attackMyTarget(unsigned who, bool speak) {
    Obj *pl = player(), *t = target(pl), *lv = level(pl); if (t && (!alive(t) || friendly(pl, t) || !isType(t, TY_MONSTER))) t = nullptr;
    if (!t) { float bd = 22; eachCharacter(lv, [&](Obj* o) { if (o != pl && isType(o, TY_MONSTER) && at<u8>(o, 0x69) && alive(o) && !friendly(pl, o)) { float d = d2(pl, o); if (d < bd) { bd = d; t = o; } } return true; }); }
    int first = -1;
    for (int i = 0; i < NUM; i++) if ((who >> i & 1) && g_c[i].ch && g_c[i].downUntil < g_now) { if (first < 0 || rnd() % 2) first = i; if (t) { g_c[i].orderUntil = g_now + 12; g_c[i].lootItem = nullptr; setTarget(g_c[i].ch, t); setState(g_c[i].ch, ST_HUNT); } }
    if (first >= 0 && speak) sayLine(first, t ? S_ATTACK : S_NOTARGET);
}
void order(Verb v, unsigned who, bool named) {
    if (isMP()) { sys(L"True Companions only works in single-player games.", 0xFFFF7070); return; }
    if (v == V_CHESTS_ON || v == V_CHESTS_OFF) { g_set.chests = v == V_CHESTS_ON; sys(g_set.chests ? L"Chests: companions open the ones they find." : L"Chests: left for you to open."); return; }
    bool acts = v == V_FOLLOW || v == V_COMEHERE || v == V_HOLD || v == V_EXPLORE || v == V_ATTACK || v == V_HEAL || v == V_AGGRESSIVE || v == V_PASSIVE || v == V_LOOT_NOW; int fallen = -1;
    std::vector<int> w; for (int i = 0; i < NUM; i++) if ((who >> i & 1) && (g_c[i].ch || v == V_RECRUIT)) { if (acts && down(i)) fallen = i; else w.push_back(i); }
    if (w.empty() && fallen >= 0) { sys(std::wstring(persona(fallen).name) + L" is down. Stand close for a few seconds to help."); return; }
    if (w.empty() && v != V_HELP && v != V_LOOT_OFF && v != V_LOOT_GOLD && v != V_LOOT_MAGIC && v != V_LOOT_ALL) { sys(named ? L"They are not travelling with you. Say \"recruit\" and a name." : L"Nobody is travelling with you yet. Say \"recruit all\", or \"recruit Lyra\"."); return; }
    auto one = [&](Say s) { if (w.size() == 1) sayLine(w[0], s); else { sayLine(w[rnd() % w.size()], s); } };
    Obj* pl = player();
    switch (v) {
    case V_RECRUIT: { int n = 0; for (int i : w) if (!g_c[i].ch || w.size() == 1) { recruit(i); n++; } if (!n) sys(L"Everyone is already here."); break; }
    case V_DISMISS: if (!named && w.size() > 1) { sys(L"To send someone home, use a name: \"dismiss Korrin\". They leave their gear on the ground for you."); break; } for (int i : w) dismiss(i); break;
    case V_FOLLOW: for (int i : w) { setMode(i, M_FOLLOW); g_c[i].passive = false; } one(S_FOLLOW); break;
    case V_COMEHERE: for (int i : w) { setMode(i, M_FOLLOW); if (d2(g_c[i].ch, pl) > 12) { setTarget(g_c[i].ch, nullptr); teleport(g_c[i].ch, level(pl), pos(pl)); } } one(S_FOLLOW); break;
    case V_HOLD: for (int i : w) { setMode(i, M_HOLD); stop(g_c[i].ch); } one(S_HOLD); break;
    case V_EXPLORE: for (int i : w) { setMode(i, M_EXPLORE); g_c[i].passive = false; } one(S_EXPLORE); break;
    case V_ATTACK: attackMyTarget(who, true); break;
    case V_AGGRESSIVE: for (int i : w) { g_c[i].passive = false; g_c[i].orderUntil = g_now + 6; } one(S_AGGRO); break;
    case V_PASSIVE: for (int i : w) { g_c[i].passive = true; setTarget(g_c[i].ch, nullptr); setState(g_c[i].ch, ST_IDLE); } one(S_PASSIVE); break;
    case V_LOOT_OFF: g_loot = LOOT_OFF; sys(L"Looting: off."); break;
    case V_LOOT_GOLD: g_loot = LOOT_GOLD; sys(L"Looting: gold and potions only."); break;
    case V_LOOT_MAGIC: g_loot = LOOT_MAGIC; sys(L"Looting: gold, potions, and anything magical or better."); break;
    case V_LOOT_ALL: g_loot = LOOT_ALL; sys(L"Looting: everything except quest items."); if (!w.empty()) one(S_LOOT); break;
    case V_LOOT_NOW: for (int i : w) g_c[i].lootOnce = true; one(S_LOOT); break;
    case V_TRADE: uiOpenTrade(w[0]); break;
    case V_GIVE: for (int i : w) takeAll(i); break;
    case V_SELL: for (int i : w) sellJunk(i, true); break;
    case V_EQUIP: for (int i : w) if (!upgradeGear(i, true)) say(i, L"I'm already wearing the best I have."); break;
    case V_HEAL: if (g_c[1].ch && g_c[1].downUntil < g_now) { extern bool castHeal(int); if (castHeal(1)) say(1, L"Hold still. Mending you now."); else say(1, L"Give me a moment, I'm still recovering my strength."); } else sys(L"Lyra is the healer, and she is not able to help right now."); break;
    case V_WHERE: for (int i : w) { Vec3 a = pos(g_c[i].ch), b = pos(pl); float d = dist(p2(a), p2(b)); say(i, d < 12 ? L"Right beside you." : L"About " + std::to_wstring((int)(d + .5f)) + L" paces away. I'm on my way if you say \"come here\".", true); } break;
    case V_STATUS: for (int i : w) { Companion& c = g_c[i]; int fr = 0; std::vector<SlotRef> it; items(c.ch, it, &fr); int pct = (int)(100 * hp(c.ch) / maxHp(c.ch));
        say(i, L"Level " + std::to_wstring(lvl(c.ch)) + L", " + std::to_wstring(pct) + L"% health, " + (down(i) ? L"down" : c.mode == M_FOLLOW ? L"following" : c.mode == M_HOLD ? L"holding" : L"scouting") + (c.passive ? L", not fighting" : L"") + L", " + std::to_wstring(fr) + L" free bag slots, weapon power " + std::to_wstring((int)(c.weapon * 100 + .5f)) + L"%."); } break;
    case V_THANKS: one(S_THANKS); break; case V_HELLO: if (w.size() > 1 && named == false) { for (int i : w) if (rnd() % 2 || i == w[0]) sayLine(i, S_HELLO); } else one(S_HELLO); break;
    case V_JOKE: one(S_JOKE); break;
    case V_HELP: sys(L"Talk normally, to everyone or by name: \"Vessa, explore\", \"everyone except Brandt hold here\".");
        sys(L"Party: recruit, dismiss, follow, hold, come here, explore, where are you, status"); sys(L"Combat: attack (your target), aggressive, passive, heal me");
        sys(L"Loot: loot everything / magic / gold / off, loot now, open chests, leave the chests"); sys(L"Gear: trade, give me your loot, sell junk, equip");
        if (g_set.defeat) sys(L"When someone is down, stand close for a few seconds to help them up. After a minute they are gone."); break;
    default: break;
    }
}
void command(const std::string& text) {
    std::wstring w = widen(text); chat(L"You: " + w, 0xFFFFFFFF); auto all = parseAll(text); Command c = all[0];
    if (c.verb == V_NONE) return;
    if (c.verb != V_CHAT) { for (auto& o : all) order(o.verb, o.who, o.named); return; }
    std::vector<int> have; for (int i = 0; i < NUM; i++) if (g_c[i].ch && (c.who >> i & 1)) have.push_back(i);
    if (have.empty()) { sys(L"Nobody is close enough to hear. Say \"recruit all\" to call your companions, or \"help\"."); return; }
    int i = have[rnd() % have.size()];
    if (g_set.llm) { Obj* pl = player(); std::string s = "Your leader is level " + std::to_string(lvl(pl)) + " with " + std::to_string((int)(100 * hp(pl) / maxHp(pl))) + "% health. You are " + (g_c[i].mode == M_EXPLORE ? "scouting ahead" : g_c[i].mode == M_HOLD ? "guarding a spot" : "walking together") + "."; llmAsk(i, text, s); }
    else sayLine(i, S_CHAT);
}

// Lyra's healing spell, cast on request or when the player is badly hurt
bool castHeal(int i) {
    static double ready = 0; Obj* ch = g_c[i].ch; if (!ch || g_now < ready || T<bool>(F_IsUsingSkill, ch)) return false;
    Obj* set = at<Obj*>(ch, 0x1bc); if (!set) return false; Obj** a = at<Obj**>(set, 0x44); u32 n = at<u32>(set, 0x48); if (n > 256) return false;
    if (d2(ch, player()) > 13) { teleport(ch, level(ch), pos(player())); }
    for (u32 k = 0; k < n; k++) if (a[k] && !_wcsicmp(at<WStr>(a[k], 0x11c).c(), L"TC_MENDINGLIGHT")) { stop(ch); setTarget(ch, nullptr); T<int>(F_SetSkill, ch, a[k], 0); T<int>(F_CastSkill, ch, -1, -1, 0); ready = g_now + 22; return true; }
    return false;
}

// ------------------------------------------------------------------ per-companion behaviour
static bool ignored(Companion& c, Obj* o) { for (auto& p : c.ignore) if (p.first == o && p.second > g_now) return true; return false; }
static void ignoreFor(Companion& c, Obj* o, double s) { c.ignore.erase(std::remove_if(c.ignore.begin(), c.ignore.end(), [](auto& p) { return p.second <= g_now; }), c.ignore.end()); c.ignore.push_back({o, g_now + s}); }
static bool busy(int st) { return st != ST_IDLE && st != ST_FIDGET && st != ST_INACTIVE; }

static Obj* findEnemy(int i, float radius) {
    Companion& c = g_c[i]; Obj* best = nullptr; float bd = radius; P2 me = p2(pos(c.ch)); float y = pos(c.ch).y;
    eachCharacter(level(c.ch), [&](Obj* o) {
        if (o == c.ch || !at<u8>(o, 0x69) || !at<u8>(o, 0x6a) || !at<u8>(o, 0x6ab) || !isType(o, TY_MONSTER) || isType(o, TY_NPC) || isType(o, TY_BREAKABLE)) return true;
        Vec3 p = pos(o); float d = dist(me, p2(p)); if (d >= bd || fabsf(p.y - y) > 6 || !alive(o) || friendly(c.ch, o) || ignored(c, o)) return true;
        bd = d; best = o; return true; });
    return best;
}
static bool engage(int i, Obj* e) { Companion& c = g_c[i]; setTarget(c.ch, e); if (target(c.ch) != e) { ignoreFor(c, e, 8); return false; } setState(c.ch, ST_HUNT); c.hasGoal = false; c.lastProgress = g_now; return true; }

// walk towards c.goal; returns 1 on arrival, -1 when stuck, 0 while on the way
static int walk(int i, float arrive) {
    Companion& c = g_c[i]; P2 me = p2(pos(c.ch)); float d = dist(me, c.goal);
    if (d <= arrive) return 1;
    if (dist(me, c.lastPos) > 1.2f) { c.lastPos = me; c.lastProgress = g_now; }     // progress = actually moving; the way round a wall often leads away from the goal first
    double still = g_now - c.lastProgress; if (still > 3.5 || g_now - c.goalSince > 60) return -1;
    if (g_now >= c.nextThink) { c.nextThink = g_now + 0.6; float x = c.goal.x, z = c.goal.z; P2 b;
        if (still > 1.3 && d > 30 && g_map.breadcrumb(me, c.goal, 38, b)) { x = b.x; z = b.z; c.nextThink = g_now + 2.0; }     // too far for the pathfinder: go back along known ground
        moveTo(c.ch, level(c.ch), x, z); }
    return 0;
}
static void setGoal(Companion& c, P2 g) { c.goal = g; c.hasGoal = true; c.goalSince = c.lastProgress = g_now; c.lastPos = p2(pos(c.ch)); c.nextThink = 0; }

static bool listed(Obj* lv, Obj* what) { bool f = false; eachItem(lv, [&](Obj* o) { f = o == what; return !f; }); return f; }
static bool onGround(Obj* o) { return (isType(o, TY_GOLD) || isType(o, TY_TAKEABLE) || isType(o, TY_SOCKETABLE)) && !at<Obj*>(o, 0x280) && at<u8>(o, 0x69); }
static void planLoot(Obj* pl) {                                     // hand out nearby drops, nearest companion first
    Obj* lv = level(pl); std::vector<Obj*> ground;
    eachItem(lv, [&](Obj* o) { if (onGround(o)) ground.push_back(o); return ground.size() < 400; });
    for (int i = 0; i < NUM; i++) if (g_c[i].lootItem && std::find(ground.begin(), ground.end(), g_c[i].lootItem) == ground.end()) { g_c[i].lootItem = nullptr; g_c[i].hasGoal = false; }
    int full[NUM] = {}; for (int i = 0; i < NUM; i++) if (g_c[i].ch) { std::vector<SlotRef> v; items(g_c[i].ch, v, &full[i]); }
    for (Obj* o : ground) {
        ItemInfo f = info(o); if (f.quest) continue; bool taken = false; for (auto& c : g_c) if (c.lootItem == o) taken = true; if (taken) continue;
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < NUM; i++) {
            Companion& c = g_c[i]; if (!c.ch || c.lootItem || c.chest || c.helping >= 0 || c.downUntil > 0 || busy(state(c.ch)) || c.orderUntil > g_now) continue;
            if (!wants(c.lootOnce ? LOOT_ALL : g_loot, f) || ignored(c, o) || (!f.gold && !f.potion && full[i] < 1)) continue;
            float d = d2(c.ch, o), r = c.mode == M_HOLD ? 8.f : c.mode == M_EXPLORE ? 20.f : 14.f; if (c.mode == M_FOLLOW && d2(pl, o) > 20) continue;
            if (d < r && d < bd) { bd = d; best = i; }
        }
        if (best >= 0) { Companion& c = g_c[best]; c.lootItem = o; c.fetchDist = 0; setGoal(c, p2(pos(o))); }
    }
    for (auto& c : g_c) if (c.lootOnce && !c.lootItem) c.lootOnce = false;
    for (int i = 0; i < NUM; i++) { Companion& c = g_c[i]; if (c.ch && !full[i] && g_loot >= LOOT_MAGIC && g_now - c.lastFull > 240) { c.lastFull = g_now; sayLine(i, S_FULL); } }
}
// loot and chests are picked by distance as the crow flies; with a wall in between the way there can be very long. Scouts may take it, everyone else stays with the group
static bool tooFar(Companion& c, Obj* pl) {
    if (c.mode == M_EXPLORE) return false; P2 me = p2(pos(c.ch)); float d = dist(me, c.goal);
    if (c.fetchDist <= 0) c.fetchDist = std::max(d, 1.f);          // measured when setting off, and again after a fight, which may have ended somewhere else
    return d > c.fetchDist + 8 || d > 26 || dist(me, c.mode == M_HOLD ? p2(c.anchor) : p2(pos(pl))) > 26;
}
static void doLoot(int i, Obj* pl) {
    Companion& c = g_c[i]; if (tooFar(c, pl)) { ignoreFor(c, c.lootItem, 60); c.lootItem = nullptr; c.hasGoal = false; stop(c.ch); return; }
    int r = walk(i, 2.2f); if (r == 0) return; Obj* it = c.lootItem; c.lootItem = nullptr; c.hasGoal = false;
    if (r < 0) { ignoreFor(c, it, 60); return; }
    if (!listed(level(c.ch), it) || !onGround(it) || d2(c.ch, it) > 7) return;     // someone was faster. The game deletes items at once, so nothing about it may be read before it is found on the ground again
    ItemInfo f = info(it); if (f.quest) return; std::wstring n = itemName(it); stop(c.ch); T<int>(F_PickupItem, c.ch, it, level(c.ch)); ignoreFor(c, it, 20);
    if (f.unique || f.legendary) say(i, std::wstring(line(i, S_RARE, rnd())) + L" (" + n + L")");
    else if (f.magic && f.equip) sys(std::wstring(persona(i).name) + L" picks up " + n + L".", 0xFF9AB0D8);
    if (f.equip) c.nextGear = g_now + 1.5;
}
// ------------------------------------------------------------------ chests
static void planChests(Obj* pl) {
    if (!g_set.chests) return; Obj* lv = level(pl);
    eachItem(lv, [&](Obj* o) {
        if (!isType(o, TY_OPENABLE) || !unitName(o) || !lootContainer(unitName(o)) || !usable(o) || locked(o)) return true;
        for (auto& c : g_c) if (c.chest == o) return true;
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < NUM; i++) {
            Companion& c = g_c[i]; if (!c.ch || c.lootItem || c.chest || c.helping >= 0 || c.downUntil > 0 || busy(state(c.ch)) || c.orderUntil > g_now || ignored(c, o)) continue;
            float d = d2(c.ch, o), r = c.mode == M_HOLD ? 8.f : c.mode == M_EXPLORE ? 22.f : 15.f; if (c.mode == M_FOLLOW && d2(pl, o) > 20) continue; if (d < r && d < bd) { bd = d; best = i; } }
        if (best >= 0) { Companion& c = g_c[best]; Vec3 g; if (!openPos(lv, pos(o), g)) g = pos(o); c.chest = o; c.fetchDist = 0; setGoal(c, p2(g)); }
        return true; });
}
static void doChest(int i, Obj* pl) {
    Companion& c = g_c[i]; Obj* o = c.chest; auto drop = [&] { c.chest = nullptr; c.hasGoal = false; };
    if (!listed(level(c.ch), o) || !usable(o)) { drop(); return; }
    if (tooFar(c, pl)) { ignoreFor(c, o, 60); drop(); stop(c.ch); return; }
    int r = d2(c.ch, o) < 3.2f ? 1 : walk(i, 1.2f); if (r == 0) return; if (r < 0 || d2(c.ch, o) > 7) { ignoreFor(c, o, 90); drop(); return; }
    stop(c.ch); drop(); ignoreFor(c, o, 120); openFor(o, pl); if (!usable(o)) sayEvent(i, E_OPENED); logf("%s opens %ls: %s", persona(i).key, unitName(o), usable(o) ? "refused" : "ok");
}
// ------------------------------------------------------------------ rescue
static bool doHelp(int i) {                                         // true while busy with it
    Companion& c = g_c[i];
    if (c.helping >= 0 && !down(c.helping)) { c.helping = -1; c.hasGoal = false; }
    if (c.helping < 0) {
        int best = -1; float bd = c.mode == M_EXPLORE ? 160.f : c.mode == M_HOLD ? 30.f : 60.f; for (int k = 0; k < NUM; k++) if (k != i && down(k) && !ignored(c, g_c[k].ch)) { bool taken = false; for (int j = 0; j < NUM; j++) if (j != i && g_c[j].ch && g_c[j].helping == k) taken = true; float d = d2(c.ch, g_c[k].ch); if (!taken && d < bd) { bd = d; best = k; } }
        if (best < 0) return false; c.helping = best; c.lootItem = c.chest = nullptr; setGoal(c, p2(pos(g_c[best].ch))); sayEvent(i, E_HELPING); }
    Obj* f = g_c[c.helping].ch; if (d2(c.ch, f) < 2.6f) { if (at<u8>(c.ch, 0x278)) stop(c.ch); c.hasGoal = true; c.goalSince = c.lastProgress = g_now; return true; }
    if (walk(i, 1.5f) < 0) { ignoreFor(c, f, 15); c.helping = -1; c.hasGoal = false; return false; } return true;
}
static void lieDown(int i, Obj* pl) {                               // ten times a second while someone is down
    Companion& c = g_c[i]; Obj* ch = c.ch; bool near_ = alive(pl) && d2(pl, ch) < 4.5f; for (int k = 0; k < NUM; k++) if (k != i && g_c[k].ch && !down(k) && d2(g_c[k].ch, ch) < 3.2f && !busy(state(g_c[k].ch))) near_ = true;
    at<u8>(ch, 0x6ab) = 0; if (state(ch) != ST_IDLE) setState(ch, ST_IDLE); if (target(ch)) setTarget(ch, nullptr); at<float>(ch, 0x560) = std::max(1.f, std::min(hp(ch), 1.f));
    c.rescue = near_ ? c.rescue + 0.1f : std::max(0.f, c.rescue - 0.05f);
    if (c.rescue >= 3) { standUp(i, true); at<float>(ch, 0x560) = maxHp(ch) * 0.5f; sayEvent(i, E_HELPED); c.anchor = pos(ch); return; }
    if (g_now >= c.downUntil) { sys(std::wstring(persona(i).name) + L" has fallen. Everything they carried is on the ground there. Say \"recruit " + persona(i).name + L"\" to start over with them.", 0xFFFF7070); standUp(i, false); dismiss(i, true); }
}
static void doExplore(int i) {
    Companion& c = g_c[i]; P2 me = p2(pos(c.ch)); g_map.visit(me);
    if (c.hasGoal) { int r = walk(i, 3.0f); if (r == 0) return; if (r < 0) { g_map.block(c.goal); c.exploreFails++; } else c.exploreFails = 0; c.hasGoal = false; }
    if (g_now < c.scoutWait) return; c.scoutWait = g_now + 0.15;
    std::vector<P2> others; for (int k = 0; k < NUM; k++) if (k != i && g_c[k].ch && g_c[k].mode == M_EXPLORE) others.push_back(g_c[k].hasGoal ? g_c[k].goal : p2(pos(g_c[k].ch)));
    Obj* lv = level(c.ch); float y = pos(c.ch).y; P2 g;
    auto r = g_map.next(me, c.heading, others, [&](P2 w, P2& got) { Vec3 o; if (!openPos(lv, {w.x, y, w.z}, o)) return false; got = {o.x, o.z}; return true; }, g);
    if (r == Explorer::RETRY) return;
    if (r == Explorer::NONE || c.exploreFails > 12) {
        c.exploreFails = 0; setMode(i, M_FOLLOW); sayLine(i, r == Explorer::NONE ? S_DONE_EXPLORING : S_LOST); return; }
    float d = std::max(0.1f, dist(me, g)); c.heading = {(g.x - me.x) / d, (g.z - me.z) / d}; setGoal(c, g);
}
static Obj* g_huntOf[NUM];
static void think(int i, Obj* pl) {                                 // runs ten times a second for each companion
    Companion& c = g_c[i]; Obj* ch = c.ch; int st = state(ch); float h = hp(ch), mh = maxHp(ch); bool combat = busy(st);
    if (lvl(ch) != lvl(pl) && !combat) setLevel(ch, lvl(pl));
    if (g_now >= c.nextWeapon) { c.nextWeapon = g_now + 1; applyWeapon(i); }
    if (g_set.defeat && c.downUntil > 0) { lieDown(i, pl); return; }
    if (g_set.defeat && h <= std::max(1.5f, mh * 0.02f)) { sayLine(i, S_DOWN); goDown(i); sys(std::wstring(persona(i).name) + L" is down, " + std::to_wstring((int)(d2(ch, pl) + .5f)) + L" paces from you. Someone has to stand close within a minute.", 0xFFFFB070); return; }
    // with Defeat=0 companions never die, they drop to 1 health, retreat, and get back up
    if (c.downUntil == 0 && h <= std::max(1.5f, mh * 0.02f)) { c.downUntil = g_now + 10; c.lootItem = nullptr; c.hasGoal = false; sayLine(i, S_DOWN); }
    else if (c.downUntil > 0 && g_now >= c.downUntil) { c.downUntil = 0; at<float>(ch, 0x560) = std::max(h, mh * 0.6f); sayLine(i, S_UP); }
    else if (!combat && h < mh && g_now - c.lastRecover > 0.5) { c.lastRecover = g_now; at<float>(ch, 0x560) = std::min(mh, h + mh * 0.0125f); }
    Obj* t = target(ch); if (c.prevTarget && c.prevTarget != t && !t && !combat && c.lastState != st && rnd() % 3 == 0) bark(i, S_KILL); c.prevTarget = t; c.lastState = st; Obj*& huntOf = g_huntOf[i];
    if (c.passive && t && c.orderUntil < g_now) { setTarget(ch, nullptr); setState(ch, ST_IDLE); return; }
    if (g_set.autoEquip && c.nextGear && g_now > c.nextGear && !combat) { c.nextGear = 0; upgradeGear(i, true); }
    if (combat || c.downUntil > 0) {
        c.fetchDist = 0;
        P2 me = p2(pos(ch));                                        // a chase that lands no blow for a while is not going to: pick something else
        if (st == ST_HUNT && t) { float th = hp(t); if (t != huntOf || th < c.huntHp - 0.5f || T<bool>(F_IsAttacking, ch) || T<bool>(F_IsUsingSkill, ch)) { huntOf = t; c.huntHp = th; c.huntSince = g_now; }
            else if (g_now - c.huntSince > (c.mode == M_FOLLOW ? 20 : 11)) { ignoreFor(c, t, 25); setTarget(ch, nullptr); setState(ch, ST_IDLE); huntOf = nullptr; } }
        if (c.mode == M_EXPLORE) g_map.visit(me); return;
    }
    if (!c.passive && (c.mode != M_FOLLOW || c.orderUntil > g_now)) { Obj* e = findEnemy(i, c.mode == M_HOLD ? (persona(i).ranged ? 15.f : 10.f) : persona(i).ranged ? 18.f : 15.f); if (e && engage(i, e)) return; }
    if (c.helping >= 0 && !c.passive) { Obj* e = findEnemy(i, 8); if (e && engage(i, e)) return; }
    if (g_set.defeat && doHelp(i)) return;
    if (c.chest) { doChest(i, pl); return; }
    if (c.lootItem) { doLoot(i, pl); return; }
    if (c.mode == M_EXPLORE) { doExplore(i); return; }
    if (c.mode == M_HOLD) { if (dist(p2(pos(ch)), p2(c.anchor)) > 3.5f) { if (!c.hasGoal) setGoal(c, p2(c.anchor)); if (walk(i, 1.8f)) c.hasGoal = false; } else c.hasGoal = false; return; }
    float d = d2(ch, pl);                                           // following: the engine keeps formation, this only handles falling far behind
    if (c.passive && d < 24) { c.farSince = 0; c.hasGoal = false; if (d > 7 && g_now >= c.nextThink) { c.nextThink = g_now + 0.4; Vec3 p = pos(pl); moveTo(ch, level(ch), p.x, p.z); } else if (d <= 5) stop(ch); return; }
    if (d < 24) { c.farSince = 0; c.hasGoal = false; return; }
    if (!c.farSince) c.farSince = g_now;
    c.goal = p2(pos(pl)); if (!c.hasGoal) setGoal(c, c.goal);
    if (walk(i, 9.0f) != 0 || g_now - c.farSince > 14 || d > 140) { teleport(ch, level(pl), pos(pl)); c.hasGoal = false; c.farSince = 0; }
}
bool aiRoams(Obj* m) { int i = companionIndex(m); return i >= 0 && (g_c[i].mode != M_FOLLOW || g_c[i].orderUntil > g_now); }
bool aiPuppet(Obj* m) {
    int i = companionIndex(m); if (i < 0) return false; Companion& c = g_c[i]; int s = at<int>(m, 0x314);
    if (g_set.defeat && c.downUntil > 0) return true;
    return (s == ST_IDLE || s == ST_FIDGET) && c.downUntil == 0 && (c.chest || c.mode != M_FOLLOW || c.lootItem || c.hasGoal || c.passive);
}
static void lookAround(Obj* pl) {                                   // things a friend would point out
    if (hp(pl) < maxHp(pl) * 0.3f && alive(pl) && g_now - g_lowHpSaid > 25) {
        g_lowHpSaid = g_now; if (g_c[1].ch && g_c[1].downUntil == 0 && castHeal(1)) sayLine(1, S_LOWPLAYER);
        else for (int k = 0, i = rnd() % NUM; k < NUM; k++, i = (i + 1) % NUM) if (g_c[i].ch && !down(i)) { sayLine(i, S_LOWPLAYER); break; } }
    eachItem(level(pl), [&](Obj* o) {
        if (!isType(o, TY_OPENABLE) || !unitName(o) || !wcsstr(unitName(o), L"CHEST") || !usable(o) || (g_set.chests && !locked(o) && lootContainer(unitName(o))) || std::find(g_seenChest.begin(), g_seenChest.end(), o) != g_seenChest.end()) return true;
        for (int i = 0; i < NUM; i++) if (g_c[i].ch && g_c[i].mode == M_EXPLORE && d2(g_c[i].ch, o) < 9) { g_seenChest.push_back(o); sayLine(i, S_CHEST); break; }
        return true; });
}
static bool g_autoDone = false;
void aiTick(Obj* pl, float dt) {
    g_now += dt; g_lastTick = GetTickCount();
    if (!playing()) {                                               // the title screen shows the last character in a small scene of its own; whoever joined there would be thrown away with it
        if (g_level || !g_chat.empty()) { logf("left the game"); g_level = nullptr; g_greeted = g_autoDone = false; g_chat.clear(); for (auto& c : g_c) c = Companion(); }
        return; }
    Obj* lv = level(pl); if (!lv) return; if (isMP()) return;
    if (lv != g_level) {
        g_level = lv; g_levelSince = g_now; g_map.reset(); g_seenChest.clear(); bool any = false;
        for (auto& c : g_c) { if (c.mode != M_FOLLOW) c.mode = M_FOLLOW; c.hasGoal = false; c.lootItem = c.chest = nullptr; c.helping = -1; c.ignore.clear(); if (c.ch) any = true; c.ch = nullptr; c.prevTarget = nullptr; c.downUntil = 0; }
        scanPets(pl); int here = 0; for (auto& c : g_c) if (c.ch) { any = true; here++; } logf("new area, %d companions here", here);
        if (!g_greeted) { g_greeted = true; sys(L"True Companions is ready. Press " + std::wstring(1, (wchar_t)g_set.talkKey) + L" to talk, " + std::wstring(1, (wchar_t)g_set.panelKey) + L" for the party panel, " + std::wstring(1, (wchar_t)g_set.attackKey) + L" to send everyone at your target.", 0xFFFFE08A);
            if (!any) sys(L"Say \"recruit all\" to call Korrin, Lyra, Brandt and Vessa.", 0xFFFFE08A); }
        else if (any) for (int k = 0, i = rnd() % NUM; k < NUM; k++, i = (i + 1) % NUM) if (g_c[i].ch) { bark(i, S_NEWAREA); break; }
    }
    scanPets(pl);
    if (g_set.autoRecruit && g_now - g_levelSince > 3) { if (!g_autoDone) { g_autoDone = true; for (int i = 0; i < NUM; i++) if (!g_c[i].ch) recruit(i); } }
    llmPoll();
    if (g_now < g_nextPlan || g_now - g_levelSince < 1.0) return; g_nextPlan = g_now + 0.1;
    if (g_now > g_nextLootScan) { g_nextLootScan = g_now + 0.5; planLoot(pl); planChests(pl); lookAround(pl); }
    for (int i = 0; i < NUM; i++) if (g_c[i].ch && at<u8>(g_c[i].ch, 0x18c) == 0) think(i, pl);
}
