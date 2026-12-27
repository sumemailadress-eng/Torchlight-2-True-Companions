#include "engine.h"
#include <algorithm>
namespace eng {
u32 D = 0;
static bool sigOk(const Sig& s, const u8* p) { for (int i = 0; i < 12; i++) if (!(s.reloc >> i & 1) && p[i] != s.b[i]) return false; return true; }
bool attach() { return attachAt(GetModuleHandleW(nullptr)); }
bool attachAt(void* image) {
    u8* m = (u8*)image; D = (u32)m - 0x400000;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(m + ((IMAGE_DOS_HEADER*)m)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != EXE_STAMP || nt->OptionalHeader.SizeOfImage != EXE_IMAGESIZE) {
        logf("This is not Torchlight II 1.27 as expected (stamp %u, size %u). Plugin stays inactive.", nt->FileHeader.TimeDateStamp, nt->OptionalHeader.SizeOfImage); return false; }
    for (auto& s : SIGS) if (!sigOk(s, (const u8*)(s.va + D))) { logf("Function %s at %08x does not match. Plugin stays inactive.", s.name, s.va); return false; }
    return true;
}
bool hookSlot(u32 slotVa, void* fn, u32 expectedVa, void** orig) {
    u32* p = (u32*)(slotVa + D); if (*p != expectedVa + D) { logf("vtable slot %08x holds %08x, expected %08x", slotVa, *p - D, expectedVa); return false; }
    DWORD o; if (!VirtualProtect(p, 4, PAGE_READWRITE, &o)) return false;
    *orig = (void*)*p; *p = (u32)fn; VirtualProtect(p, 4, o, &o); return true;
}
bool hookImport(HMODULE h, const char* dll, const char* fn, void* repl, void** orig) {
    u8* m = (u8*)h; IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(m + ((IMAGE_DOS_HEADER*)m)->e_lfanew);
    auto d = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]; if (!d.VirtualAddress) return false;
    void* want = (void*)GetProcAddress(GetModuleHandleA(dll), fn); if (!want) return false;
    for (auto* e = (IMAGE_IMPORT_DESCRIPTOR*)(m + d.VirtualAddress); e->Name; e++) {
        if (_stricmp((char*)m + e->Name, dll)) continue;
        for (void** t = (void**)(m + e->FirstThunk); *t; t++) if (*t == want) {
            DWORD o; if (!VirtualProtect(t, 4, PAGE_READWRITE, &o)) return false;
            *orig = *t; *t = repl; VirtualProtect(t, 4, o, &o); return true; }
    }
    return false;
}
Obj* spawnPet(Obj* pl, Obj* lv, const wchar_t* unit) {
    Obj* mgr = at<Obj*>(lv, 0x1a8); if (!mgr) return nullptr;
    Obj* mon = T<Obj*>(F_CreateMonsterByName, mgr, unit, 0, 0); if (!mon) return nullptr;
    T<int>(F_SetAlignment, mon, 1);
    Vec3 p = pos(pl), o; p.x += 1.5f; if (!openPos(lv, p, o)) o = pos(pl);
    Obj* ch = T<Obj*>(F_AddCharacter, lv, mon, &o, 0, 0, 1); if (!ch) return nullptr;
    T<int>(F_SetPathLimit, ch, 6000); at<int>(ch, 0x7e4) = 2;
    T<int>(F_AddPet, pl, ch); return ch;
}
struct Colour { float f[4]; u32 argb; u32 valid; };
void floatText(Obj* over, const wchar_t* s, unsigned argb) {
    typedef void(__thiscall* Ctor)(void*, float, float, float, float);
    static Ctor ctor = (Ctor)GetProcAddress(GetModuleHandleA("CEGUIBase.dll"), "??0colour@CEGUI@@QAE@MMMM@Z");
#ifdef TC_TEST
    struct Fake { void set(float, float, float, float) {} }; if (!ctor) { void (Fake::*f)(float, float, float, float) = &Fake::set; memcpy(&ctor, &f, sizeof ctor); }
#endif
    Obj* lv = level(over); if (!lv || !ctor) return; Obj* gc = at<Obj*>(lv, 0x27c); Obj* tx = gc ? at<Obj*>(gc, 0x34) : nullptr; if (!tx) return;
    Colour a = {}, b = {}; ctor(&a, ((argb >> 16) & 255) / 255.f, ((argb >> 8) & 255) / 255.f, (argb & 255) / 255.f, 1.f); ctor(&b, 0, 0, 0, 1.f);
    Vec3 p = pos(over); p.y += 2.4f; WArg w(s);
    T<int>(F_FloatingText, tx, &p, (WStr*)&w, 1.0f, 255.0f, a, b, 1, 0);
}
}
