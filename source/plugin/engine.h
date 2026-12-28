// True Companions - bridge to Torchlight2.exe 1.27 (32-bit). Every address below was recovered from that exact
// build; Engine::attach() compares the first 12 bytes of every function used and refuses to run on any mismatch.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#include <vector>
#include <cmath>
#include <cstdio>

typedef unsigned int u32; typedef unsigned char u8;
struct Vec3 { float x, y, z; };
typedef u8 Obj;                                                     // any engine object, accessed by offset
template <class T> inline T& at(void* o, u32 off) { return *(T*)((u8*)o + off); }

void logf(const char* f, ...);

namespace eng {
extern u32 D;                                                       // load address - 0x400000
struct Sig { const char* name; u32 va; u32 reloc; u8 b[12]; };        // reloc: bytes rewritten by the loader, checked after adjusting
#include "signatures.h"

template <class R, class... A> inline R T(u32 va, void* self, A... a) { return ((R(__thiscall*)(void*, A...))(va + D))(self, a...); }
template <class R, class... A> inline R V(void* self, u32 slot, A... a) { return ((R(__thiscall*)(void*, A...))(*(u32*)(*(u32*)self + slot)))(self, a...); }

enum Type { TY_POTION = 0x21, TY_GOLD = 0x22, TY_ITEM = 2, TY_TAKEABLE = 0x1f, TY_PLAYER = 0x1c, TY_MONSTER = 0x1b, TY_CONTAINER = 0x1e, TY_OPENABLE = 0x28,
            TY_BREAKABLE = 0x1d, TY_NPC = 0x68, TY_QUEST = 0x67, TY_EQUIPPABLE = 0x102, TY_UNIQUE = 0x36, TY_MAGIC = 0x37, TY_LEGENDARY = 0x11c, TY_SOCKETABLE = 0x78,
            TY_SPELL = 0x81, TY_WEAPON = 8, TY_SHIELD = 0x15, TY_HELMET = 0xc, TY_CHEST = 0xf, TY_BOOTS = 0x10, TY_RING = 0x11, TY_BELT = 0x12, TY_SHOULDER = 0x14, TY_GLOVES = 0x17,
            TY_NECKLACE = 0x18, TY_PANTS = 0xb6, TY_STAFF = 0x3d, TY_BOW = 0x24, TY_CROSSBOW = 0x6e, TY_FIST = 0xb2, TY_2HMELEE = 0xf3, TY_2HMACE = 0xbb, TY_2HAXE = 0xb3, TY_2HSWORD = 0xb4,
            TY_LEVELITEM = 0xf1, TY_PETONLY = 0x7d };
enum State { ST_INACTIVE, ST_FIDGET, ST_IDLE, ST_ATTACK, ST_HUNT, ST_DYING, ST_DEAD, ST_GETITEM, ST_OPERATE, ST_APPROACH, ST_FLEE, ST_GETRANGE, ST_SPAWN, ST_CASTSKILL, ST_PERFORMSKILL, ST_SKILLAPPROACH };

// Visual C++ 2008 std::wstring as the game lays it out
struct WStr { u32 pad; union { wchar_t buf[8]; wchar_t* ptr; }; u32 size, cap;
    const wchar_t* c() const { return cap >= 8 ? ptr : buf; } };
struct WArg : WStr { explicit WArg(const wchar_t* s) { pad = 0; size = (u32)wcslen(s); if (size < 8) { cap = 7; wcscpy_s(buf, s); } else { cap = size; ptr = (wchar_t*)s; } } };

inline Obj* game() { return ((Obj*(__cdecl*)())(F_GetGameClient + D))(); }
inline Obj* player() { Obj* g = game(); return g ? at<Obj*>(g, 0x2c) : nullptr; }
inline bool playing() { Obj* g = game(); return g && at<int>(g, 0x1b60) == 1; }     // the game's own state: 0 title screen, 1 playing alone, 7 multiplayer, 9 quitting
inline bool isMP() { Obj* g = game(); return g && T<bool>(F_IsMP, g); }
inline Obj* level(Obj* ch) { Obj* r = at<Obj*>(ch, 0x1c4); return r ? T<Obj*>(F_LevelRefGet, r) : nullptr; }
inline bool isType(Obj* o, int t) { return T<bool>(F_IsUnitType, o, t); }
inline Vec3 pos(Obj* o) { Vec3 v = {0, 0, 0}; T<Vec3*>(F_GetPosition, o, &v, 1); return v; }
inline bool alive(Obj* c) { return T<bool>(F_IsAlive, c) && at<float>(c, 0x560) > 0; }
inline float hp(Obj* c) { return at<float>(c, 0x560); }
inline float maxHp(Obj* c) { int m = T<int>(F_GetMaxHP, c); return m > 0 ? (float)m : 1.f; }
inline int lvl(Obj* c) { return at<int>(c, 0x110); }
inline int state(Obj* c) { return at<int>(c, 0x314); }
inline void setState(Obj* c, int s) { V<int>(c, 0x200, s, 0); }
inline Obj* target(Obj* c) { return at<Obj*>(c, 0x320); }
inline void setTarget(Obj* c, Obj* t) { T<int>(F_SetTarget, c, t); }
inline bool friendly(Obj* a, Obj* b) { return T<bool>(F_IsFriendly, a, b); }
inline void moveTo(Obj* c, Obj* lv, float x, float z) { T<int>(F_SetRun, c, 1, 1); V<int>(c, 0x1f8, lv, x, z, 0, 0); }
inline void stop(Obj* c) { T<int>(F_Stop, c, 0, 1); }
inline const wchar_t* unitName(Obj* c) { return at<WStr>(c, 0x30).c(); }
inline Obj* inventory(Obj* c) { return at<Obj*>(c, 0x5d0); }
inline void setLevel(Obj* c, int l) { V<int>(c, 0x1d4, l, 0, 1); }

struct Node { Obj* o; Node* next; };
template <class F> void each(Obj* lv, u32 list, F f) {
    void** L = at<void**>(lv, list); if (!L) return; int guard = 0;
    for (Node* n = (Node*)*L; n && guard++ < 20000;) { Node* nx = n->next; if (n->o && !f(n->o)) return; n = nx; }
}
template <class F> void eachCharacter(Obj* lv, F f) { each(lv, 0x94, f); }
template <class F> void eachItem(Obj* lv, F f) { each(lv, 0x98, f); }

// inventory: containers 0 = worn, 16/17/18 = the three bags. Stash, trade and quest containers are never touched.
enum { C_BODY = 0, C_ARMS = 16, C_CONSUM = 17, C_SPELLS = 18 };
struct SlotRef { Obj* item; int container; };
inline void items(Obj* ch, std::vector<SlotRef>& out, int* freeArms = nullptr) {
    Obj* inv = inventory(ch); if (freeArms) *freeArms = 0; if (!inv) return;
    u32 nc = at<u32>(inv, 0x1c); Obj** ca = at<Obj**>(inv, 0x18); if (nc > 64) return;
    for (u32 i = 0; i < nc; i++) {
        Obj* c = ca[i]; if (!c) continue; int id = at<int>(c, 0x2c);
        if (id != C_BODY && id != C_ARMS && id != C_CONSUM && id != C_SPELLS) continue;
        u32 ns = at<u32>(c, 0x20); Obj** sa = at<Obj**>(c, 0x1c); if (ns > 512) continue;
        for (u32 k = 0; k < ns; k++) if (sa[k]) { Obj* it = at<Obj*>(sa[k], 0x34); if (it) out.push_back({it, id}); else if (freeArms && id == C_ARMS) ++*freeArms; }
    }
}
inline bool give(Obj* from, Obj* to, Obj* item, bool equip) {        // bag to bag, puts the item back if the other bag is full
    Obj *a = inventory(from), *b = inventory(to); if (!a || !b) return false;
    T<int>(F_InvRemoveItem, a, item);
    if (T<Obj*>(F_InvAddItem, b, item, (int)equip, 1)) return true;
    T<Obj*>(F_InvAddItem, a, item, 0, 1); return false;
}
inline const wchar_t* itemName(Obj* it) { return at<WStr>(it, 0x208).c(); }
inline int value(Obj* it) { int v = at<int>(it, 0x2a8); if (v <= 0) { T<int>(F_ComputeValue, it); v = at<int>(it, 0x2a8); } return v; }
inline int sellValue(Obj* it) { value(it); return std::max(1, at<int>(it, 0x2ac)); }
inline bool openPos(Obj* lv, Vec3 near_, Vec3& out) {
    Vec3 none = {-999, -999, -999}; out = none; Vec3* r = T<Vec3*>(F_FindOpenPos, lv, &out, &near_, 5.0f, 0, &none);
    if (r) out = *r; return out.x > -990 || out.z > -990;
}
inline void teleport(Obj* c, Obj* lv, Vec3 p) { Vec3 o; if (!openPos(lv, p, o)) o = p; stop(c); T<int>(F_SetPosition, c, &o); }

// Visual C++ 2008 std::string
struct NStr { u32 pad; union { char buf[16]; char* ptr; }; u32 size, cap; explicit NStr(const char* s) : pad(0), size((u32)strlen(s)), cap(15) { memset(buf, 0, 16); strncpy_s(buf, s, 15); } };
inline void playAnim(Obj* c, const char* name, bool loop) { NStr s(name); T<int>(F_PlayAnim, c, &s, (int)loop, 0.2f, 1.0f); }
// chests and other containers. A keyed or quest-bound one has a name in these fields.
inline bool usable(Obj* o) { return at<u8>(o, 0x22d) && *(u32*)(*(u32*)o + 0x198) == F_TriggerActivate + D; }
inline bool locked(Obj* o) { return at<WStr>(o, 0x334).size || at<WStr>(o, 0x358).size || at<WStr>(o, 0x374).size; }
inline bool openFor(Obj* o, Obj* pl) { return V<bool>(o, 0x198, pl); }                         // the call the game makes when the player clicks it
// natural attack: maximum damage per type at +0x30, minimum at +0x4c, rewritten by the engine whenever the level changes
inline int* naturalAttack(Obj* c) { Obj** a = at<Obj**>(c, 0x42c); return at<u32>(c, 0x438) && a && a[0] ? (int*)(a[0] + 0x30) : nullptr; }

Obj* spawnPet(Obj* pl, Obj* lv, const wchar_t* unit);
void floatText(Obj* over, const wchar_t* s, unsigned argb);
bool attachAt(void* image);
bool attach();                                                      // checks the exe, returns false (and changes nothing) when it is not the known build
bool hookSlot(u32 slotVa, void* fn, u32 expectedVa, void** orig);
bool hookImport(HMODULE m, const char* dll, const char* fn, void* repl, void** orig);
}
