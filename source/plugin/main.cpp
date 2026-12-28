// True Companions - loaded by the game's graphics engine as an ordinary Ogre plugin (one extra line in Plugins.cfg).
#include "plugin.h"
#include <cstdarg>
#include <shlobj.h>
HMODULE g_self; Settings g_set; static FILE* g_log; static bool g_off; static int g_faults;
typedef int(__thiscall* Think)(void*, float, int);
static Think g_playerThink, g_monThink; static float* g_leash;

void logf(const char* f, ...) { if (!g_log) return; va_list a; va_start(a, f); SYSTEMTIME t; GetLocalTime(&t); fprintf(g_log, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond); vfprintf(g_log, f, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
static std::wstring docs() { wchar_t p[MAX_PATH] = L""; SHGetFolderPathW(0, CSIDL_PERSONAL, 0, 0, p); return std::wstring(p) + L"\\My Games\\Runic Games\\Torchlight 2\\"; }
static int key(const wchar_t* ini, const wchar_t* k, int d) { wchar_t b[16]; GetPrivateProfileStringW(L"Keys", k, L"", b, 16, ini); return b[0] ? towupper(b[0]) : d; }
static void settings() {
    wchar_t m[MAX_PATH]; GetModuleFileNameW(g_self, m, MAX_PATH); std::wstring p = m; p = p.substr(0, p.find_last_of(L'\\') + 1) + L"TrueCompanions.ini"; const wchar_t* f = p.c_str(); auto n = [&](const wchar_t* s, const wchar_t* k, int d) { return (int)GetPrivateProfileIntW(s, k, d, f); };
    g_set.talkKey = key(f, L"Talk", 'T'); g_set.panelKey = key(f, L"Panel", 'K'); g_set.attackKey = key(f, L"Attack", 'G'); g_set.loot = std::max(0, std::min(3, n(L"Party", L"Loot", 2)));
    g_set.overhead = n(L"Party", L"OverheadSpeech", 1) != 0; g_set.barks = n(L"Party", L"Barks", 1) != 0; g_set.autoEquip = n(L"Party", L"AutoEquip", 1) != 0; g_set.autoRecruit = n(L"Party", L"AutoRecruit", 0) != 0; g_set.chests = n(L"Party", L"OpenChests", 1) != 0; g_set.defeat = n(L"Party", L"Defeat", 1) != 0;
    g_set.uiScale = std::max(60, std::min(200, n(L"Interface", L"ScalePercent", 100))) / 100.f; g_set.llm = n(L"LocalAI", L"Enabled", 0) != 0; g_set.llmPort = n(L"LocalAI", L"Port", 11434);
    wchar_t b[128]; GetPrivateProfileStringW(L"LocalAI", L"Model", L"llama3.2", b, 128, f); g_set.llmModel = narrow(b); g_loot = (brain::LootRule)g_set.loot;
}
static int filter(EXCEPTION_POINTERS* e, const char* where) {
    g_faults++; logf("fault %08x at %08x in %s (%d)", e->ExceptionRecord->ExceptionCode, (u32)e->ExceptionRecord->ExceptionAddress - eng::D, where, g_faults);
    if (g_faults > 8) { g_off = true; logf("companion brain switched off after repeated faults; the game carries on without it"); } return EXCEPTION_EXECUTE_HANDLER; }
static void tick(void* self, float dt) { __try { if ((Obj*)self == eng::player()) { uiInit(); aiTick((Obj*)self, dt); } } __except (filter(GetExceptionInformation(), "tick")) {} }
static bool puppet(void* m) { __try { return aiPuppet((Obj*)m); } __except (filter(GetExceptionInformation(), "puppet")) { return false; } }
static int __fastcall playerThink(void* self, void*, float dt, int b) { int r = g_playerThink(self, dt, b); if (!g_off) tick(self, dt); return r; }
static int __fastcall monThink(void* self, void*, float dt, int b) {
    if (g_off || companionIndex((Obj*)self) < 0) return g_monThink(self, dt, b);
    if (puppet(self)) return 0;
    if (!aiRoams((Obj*)self)) return g_monThink(self, dt, b);
    float old = *g_leash; *g_leash = 100000.f; int r = g_monThink(self, dt, b); *g_leash = old; return r;     // roaming: do not give up targets for being far from the player
}
extern "C" __declspec(dllexport) void __cdecl dllStartPlugin() {
    static bool once; if (once) return; once = true; wchar_t x[MAX_PATH]; GetModuleFileNameW(nullptr, x, MAX_PATH); if (!wcsstr(_wcslwr(x), L"torchlight2.exe")) return;  // editor and other tools: do nothing
    HMODULE pin; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)&dllStartPlugin, &pin);   // our hooks outlive the unload at exit
    std::wstring d = docs(); g_log = _wfsopen((d + L"TrueCompanions.log").c_str(), L"w", _SH_DENYWR); logf("True Companions 1.1.2"); settings();
    if (!eng::attach()) return;
    g_leash = (float*)(0x225b1e8 + eng::D); if (*g_leash != 35.0f) { logf("leash constant is %f, expected 35. Plugin stays inactive.", *g_leash); return; }
    DWORD o; if (!VirtualProtect(g_leash, 4, PAGE_READWRITE, &o)) { logf("could not unlock leash constant"); return; }
    if (!eng::hookSlot(0x225b42c + 0x208, (void*)monThink, 0x5af310, (void**)&g_monThink)) return;
    if (!eng::hookSlot(0x225c68c + 0x208, (void*)playerThink, 0x531fd0, (void**)&g_playerThink)) return;
    logf("attached to Torchlight II 1.27");
}
extern "C" __declspec(dllexport) void __cdecl dllStopPlugin() { g_off = true; uiShutdown(); logf("stopped"); }
#ifdef TC_TEST
void mainTestHook(void* p, void* m, float* l) { g_playerThink = (Think)p; g_monThink = (Think)m; g_leash = l; g_log = stderr; } void mainTestPlayer(void* s, float dt) { playerThink(s, 0, dt, 0); } void mainTestMon(void* s, float dt) { monThink(s, 0, dt, 0); } int mainTestFaults() { return g_faults; } void mainTestSettings() { settings(); }
#endif
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID) { if (r == DLL_PROCESS_ATTACH) { g_self = h; DisableThreadLibraryCalls(h); } return TRUE; }
