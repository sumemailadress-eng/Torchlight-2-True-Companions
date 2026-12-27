// True Companions - in-game window: party panel, chat log with input line, and the trade window.
// Drawn with the game's own CEGUI skin and fonts. It is laid out from scratch 20 times a second into a pool of
// widgets, and only the properties that changed are sent to CEGUI.
#include "plugin.h"
#include <map>
#include <windowsx.h>
using namespace brain;

namespace ce {                                                      // CEGUI 0.6.2, taken from the game's CEGUIBase.dll exports
typedef void Win;
static FARPROC f[32]; static bool ok = false;
enum { SysGet, SysSheet, WmGet, WmCreate, WmDestroy, WmPresent, WmGetWin, WSetText, WSetArea, WAdd, PSet, WVisible, WTop, WPass, WFont, WFront, WPixel, StrCtor, StrDtor, WGetFont, FExtent, WZ, WActive, WClass, N };
static const char* names[N] = {"?getSingletonPtr@System@CEGUI@@SAPAV12@XZ", "?getGUISheet@System@CEGUI@@QBEPAVWindow@2@XZ",
    "?getSingletonPtr@?$Singleton@VWindowManager@CEGUI@@@CEGUI@@SAPAVWindowManager@2@XZ", "?createWindow@WindowManager@CEGUI@@QAEPAVWindow@2@ABVString@2@00@Z",
    "?destroyWindow@WindowManager@CEGUI@@QAE_NPAVWindow@2@@Z", "?isWindowPresent@WindowManager@CEGUI@@QBE_NABVString@2@@Z", "?getWindow@WindowManager@CEGUI@@QBEPAVWindow@2@ABVString@2@@Z",
    "?setText@Window@CEGUI@@QAEXABVString@2@@Z", "?setArea@Window@CEGUI@@QAEXABVURect@2@@Z", "?addChildWindow@Window@CEGUI@@QAEXPAV12@@Z", "?setProperty@PropertySet@CEGUI@@QAEXABVString@2@0@Z",
    "?setVisible@Window@CEGUI@@QAEX_N@Z", "?setAlwaysOnTop@Window@CEGUI@@QAEX_N@Z", "?setMousePassThroughEnabled@Window@CEGUI@@QAEX_N@Z", "?setFont@Window@CEGUI@@QAEXABVString@2@@Z",
    "?moveToFront@Window@CEGUI@@QAEX_N@Z", "?getPixelSize@Window@CEGUI@@QBE?AVSize@2@XZ", "??0String@CEGUI@@QAE@PBE@Z", "??1String@CEGUI@@QAE@XZ", "?getFont@Window@CEGUI@@QBEPAVFont@2@_N@Z",
    "?getTextExtent@Font@CEGUI@@QAEMABVString@2@M@Z", "?setZOrderingEnabled@Window@CEGUI@@QAEX_N@Z", "?getActiveChild@Window@CEGUI@@QAEPAV12@XZ", "?testClassName@Window@CEGUI@@QBE_NABVString@2@@Z"};
template <class R, class... A> R C(int i, void* self, A... a) { return ((R(__thiscall*)(void*, A...))f[i])(self, a...); }
struct Str { __declspec(align(8)) char b[256]; Str(const char* s) { C<void*>(StrCtor, b, (const u8*)s); } Str(const std::string& s) : Str(s.c_str()) {} ~Str() { C<void>(StrDtor, b); } Str(const Str&) = delete; };
struct UD { float s, o; }; struct URect { UD x0, y0, x1, y1; }; struct Size { float w, h; };
static bool load() { HMODULE m = GetModuleHandleA("CEGUIBase.dll"); if (!m) return false; for (int i = 0; i < N; i++) if (!(f[i] = GetProcAddress(m, names[i]))) { logf("CEGUI export missing: %s", names[i]); return false; } return ok = true; }
static void* wm() { return ((void*(__cdecl*)())f[WmGet])(); }
static Win* sheet() { void* s = ((void*(__cdecl*)())f[SysGet])(); return s ? C<Win*>(SysSheet, s) : nullptr; }
static void prop(Win* w, const char* k, const std::string& v) { Str a(k), b(v); C<void>(PSet, w, (void*)a.b, (void*)b.b); }
static void area(Win* w, float x, float y, float ww, float h) { URect r = {{0, x}, {0, y}, {0, x + ww}, {0, y + h}}; C<void>(WSetArea, w, &r); }
}

struct Item { ce::Win* w; float x, y, ww, h; std::string text; unsigned col; int style; bool vis; };
static std::vector<Item> g_img, g_txt; static size_t g_ni, g_nt; static ce::Win *g_root, *g_rootI, *g_rootT, *g_sheet; static float W_, H_, S_ = 1;
struct Hot { float x0, y0, x1, y1; int act, arg; }; static std::vector<Hot> g_hot, g_panels;
static HWND g_wnd; static WNDPROC g_prev; static bool g_ready, g_failed, g_showPanel = true, g_chatOpen, g_eatChar, g_mouseCap, g_worldDrag, g_hidden = true; static int g_trade = -1, g_pageL, g_pageR, g_scroll; static std::wstring g_input; static float g_mx, g_my; static std::vector<std::wstring> g_history; static int g_histPos;
static std::map<std::wstring, float> g_widths; static double g_chatShown = 0;
enum { A_NONE, A_RECRUIT, A_FOLLOW, A_HOLD, A_EXPLORE, A_PASSIVE, A_BAG, A_ALLFOLLOW, A_ALLEXPLORE, A_ATTACK, A_HIDE, A_CLOSETRADE, A_TAKE, A_GIVE, A_TAKEALL, A_SELL, A_TAB, A_CHAT, A_PREVL, A_NEXTL, A_PREVR, A_NEXTR, A_LOOT, A_RECRUITALL };
bool uiChatOpen() { return g_chatOpen; }
void uiOpenTrade(int who) { g_trade = who; g_pageL = g_pageR = 0; }
static LARGE_INTEGER g_f; static double wall() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)t.QuadPart / g_f.QuadPart; }

static ce::Win* mk(const char* type, const std::string& name, ce::Win* parent) { ce::Str t(type), n(name), e(""); ce::Win* w = ce::C<ce::Win*>(ce::WmCreate, ce::wm(), (void*)t.b, (void*)n.b, (void*)e.b); ce::C<void>(ce::WPass, w, 1); ce::C<void>(ce::WAdd, parent, w); return w; }
static bool present(const char* n) { ce::Str s(n); return ce::C<bool>(ce::WmPresent, ce::wm(), (void*)s.b); }
static void forget() { g_img.clear(); g_txt.clear(); g_root = g_rootI = g_rootT = nullptr; g_widths.clear(); }
static bool ensureRoot() {                                          // (re)builds after the game swaps its interface, e.g. on returning to the menu
    ce::Win* sh = ce::sheet(); if (!sh) return false;
    if (g_root && !present("TC_Root")) forget();
    if (g_root && sh != g_sheet) { ce::C<void>(ce::WAdd, sh, g_root); }
    if (!g_root) {
        if (present("TC_Root")) { ce::Str n("TC_Root"); ce::C<bool>(ce::WmDestroy, ce::wm(), ce::C<ce::Win*>(ce::WmGetWin, ce::wm(), (void*)n.b)); }
        g_root = mk("DefaultWindow", "TC_Root", sh); ce::C<void>(ce::WTop, g_root, 1); g_rootI = mk("DefaultWindow", "TC_RootI", g_root); g_rootT = mk("DefaultWindow", "TC_RootT", g_root); g_hidden = false; }
    g_sheet = sh; ce::Size s = {}; ce::C<ce::Size*>(ce::WPixel, sh, &s); if (s.w < 200 || s.h < 200) return false;
    if (s.w != W_ || s.h != H_) { W_ = s.w; H_ = s.h; g_widths.clear(); for (auto* r : {g_root, g_rootI, g_rootT}) ce::area(r, 0, 0, W_, H_); }
    else if (g_img.empty()) for (auto* r : {g_root, g_rootI, g_rootT}) ce::area(r, 0, 0, W_, H_);
    S_ = H_ / 768.f * g_set.uiScale; return true;
}
static std::string hex(unsigned c) { char b[16]; sprintf_s(b, "%08X", c); return b; }
static Item& pool(std::vector<Item>& v, size_t i, bool image) {
    while (v.size() <= i) { Item it = {}; it.w = mk(image ? "ceguiWidget/StaticImage" : "ceguiWidget/StaticText", std::string(image ? "TC_I" : "TC_T") + std::to_string(v.size()), image ? g_rootI : g_rootT);
        ce::C<void>(ce::WZ, it.w, 0); it.vis = true; it.style = -1; it.col = 1; it.text = "\x01"; it.x = -1e9f; if (!image) { ce::Str f("ArialSmall"); ce::C<void>(ce::WFont, it.w, (void*)f.b); ce::prop(it.w, "VertFormatting", "CentreAligned"); } v.push_back(it); }
    return v[i];
}
static void place(Item& it, float x, float y, float w, float h) { if (it.x != x || it.y != y || it.ww != w || it.h != h) { ce::area(it.w, x, y, w, h); it.x = x; it.y = y; it.ww = w; it.h = h; } if (!it.vis) { ce::C<void>(ce::WVisible, it.w, 1); it.vis = true; } }
// ---- drawing primitives, in 768-line units relative to an origin
static float ox, oy;
static void box(float x, float y, float w, float h, unsigned argb, bool solid = false) {
    Item& it = pool(g_img, g_ni++, true); place(it, floorf(ox + x * S_), floorf(oy + y * S_), ceilf(w * S_), ceilf(h * S_));
    if (it.style != 0) { ce::prop(it.w, "Image", "set:IngameTextureSheets image:white_bar_scaleable"); it.style = 0; }
    if (it.col != argb) { std::string c = hex(argb); ce::prop(it.w, "ImageColours", "tl:" + c + " tr:" + c + " bl:" + c + " br:" + c); it.col = argb; }
    bool pass = !solid; if ((it.text == "s") != solid || it.text == "\x01") { ce::C<void>(ce::WPass, it.w, (int)pass); it.text = solid ? "s" : "p"; }
}
static std::string clean(const std::wstring& s) { std::wstring o; for (wchar_t c : s) { if (c == L'|') continue; if (c >= 32) o += c; } return narrow(o); }  // '|' starts a colour code in the game's text
static void text(float x, float y, float w, float h, const std::wstring& s, unsigned col = 0xFFFFFFFF, int align = 0) {
    Item& it = pool(g_txt, g_nt++, false); place(it, floorf(ox + x * S_), floorf(oy + y * S_), ceilf(w * S_), ceilf(h * S_)); std::string t = clean(s);
    if (it.style != align) { ce::prop(it.w, "HorzTextFormatting", align == 1 ? "CentreAligned" : align == 2 ? "RightAligned" : "LeftAligned"); it.style = align; }
    if (it.col != col) { ce::prop(it.w, "TextColour", hex(col)); it.col = col; }
    if (it.text != t) { ce::Str a(t); ce::C<void>(ce::WSetText, it.w, (void*)a.b); it.text = t; }
}
static float width(const std::wstring& s) {                         // in 768-line units
    auto k = g_widths.find(s); if (k != g_widths.end()) return k->second; if (g_txt.empty()) pool(g_txt, 0, false); void* f = ce::C<void*>(ce::WGetFont, g_txt[0].w, 1); float w = s.size() * 6.f;
    if (f) { ce::Str a(clean(s)); w = ce::C<float>(ce::FExtent, f, (void*)a.b, 1.0f) / S_; } if (g_widths.size() > 4000) g_widths.clear(); return g_widths[s] = w;
}
static std::wstring fit(std::wstring s, float w) { if (width(s) <= w) return s; while (s.size() > 1 && width(s + L"..") > w) s.pop_back(); return s + L".."; }
static void hot(float x, float y, float w, float h, int act, int arg) { g_hot.push_back({ox + x * S_, oy + y * S_, ox + (x + w) * S_, oy + (y + h) * S_, act, arg}); }
static bool over(float x, float y, float w, float h) { return g_mx >= ox + x * S_ && g_mx < ox + (x + w) * S_ && g_my >= oy + y * S_ && g_my < oy + (y + h) * S_; }
static void button(float x, float y, float w, float h, const std::wstring& s, int act, int arg, bool on = false) {
    bool o = over(x, y, w, h); box(x, y, w, h, on ? (o ? 0xFFB08038 : 0xFF8A6228) : (o ? 0xE0545A66 : 0xD0343842)); text(x, y, w, h, s, on ? 0xFFFFF0C8 : 0xFFD8D8D8, 1); hot(x, y, w, h, act, arg);
}
static void panel(float x, float y, float w, float h) { box(x, y, w, h, 0xFF6E5A34, true); box(x + 1, y + 1, w - 2, h - 2, 0xF0101318); g_panels.push_back({ox + x * S_, oy + y * S_, ox + (x + w) * S_, oy + (y + h) * S_, 0, 0}); }

static void drawParty() {
    ox = 8 * S_; oy = 170 * S_; const float w = 236; float h = 24 + NUM * 45 + 26; panel(0, 0, w, h);
    text(8, 2, 120, 20, L"Companions", 0xFFFFD98A); button(w - 24, 3, 20, 17, L"_", A_HIDE, 0);
    float y = 23;
    for (int i = 0; i < NUM; i++, y += 45) {
        Companion& c = g_c[i]; box(4, y, w - 8, 43, 0x90282C34); text(9, y + 1, 110, 17, persona(i).name, c.ch ? persona(i).colour : 0xFF808080);
        if (!c.ch) { text(9, y + 19, 110, 18, widen(persona(i).cls), 0xFF707070); button(w - 84, y + 11, 74, 21, c.wanted ? L"On the way" : L"Recruit", c.wanted ? A_NONE : A_RECRUIT, i); continue; }
        float f = std::min(1.f, std::max(0.f, eng::hp(c.ch) / eng::maxHp(c.ch))); box(72, y + 6, 92, 8, 0xFF1A0E0E); if (f > 0.01f) box(73, y + 7, 90 * f, 6, f > .5f ? 0xFF3FA84A : f > .25f ? 0xFFC9A227 : 0xFFC23B2E);
        text(166, y + 1, 62, 17, c.downUntil > 0 ? (c.rescue > 0 ? L"Getting up" : g_set.defeat ? L"Down " + std::to_wstring((int)std::max(0., c.downUntil - g_now)) + L"s" : std::wstring(L"Down!")) : c.helping >= 0 ? L"Helping" : c.chest ? L"Opening" : eng::state(c.ch) == eng::ST_HUNT || eng::state(c.ch) == eng::ST_ATTACK || eng::state(c.ch) == eng::ST_PERFORMSKILL ? L"Fighting" : c.lootItem ? L"Looting" : L"Level " + std::to_wstring(eng::lvl(c.ch)), c.downUntil > 0 ? 0xFFFF7060 : 0xFFA8A8A8, 2);
        const float b = 43.6f; button(8, y + 20, b, 19, L"Follow", A_FOLLOW, i, c.mode == M_FOLLOW); button(8 + b + 1, y + 20, b, 19, L"Hold", A_HOLD, i, c.mode == M_HOLD); button(8 + 2 * (b + 1), y + 20, b, 19, L"Scout", A_EXPLORE, i, c.mode == M_EXPLORE);
        button(8 + 3 * (b + 1), y + 20, b, 19, L"Fight", A_PASSIVE, i, !c.passive); button(8 + 4 * (b + 1), y + 20, b - 2, 19, L"Bag", A_BAG, i, g_trade == i);
    }
    bool any = false; for (auto& c : g_c) any |= c.ch != nullptr;
    if (!any) button(6, y + 2, w - 12, 20, L"Recruit all", A_RECRUITALL, 0);
    else { static const wchar_t* L[] = {L"Loot: off", L"Loot: gold", L"Loot: magic", L"Loot: all"}; button(6, y + 2, 74, 20, L"All follow", A_ALLFOLLOW, 0); button(82, y + 2, 70, 20, L"All attack", A_ATTACK, 0); button(154, y + 2, 76, 20, L[g_loot], A_LOOT, 0); }
}
static void drawChat() {
    const float w = 400, lh = 15; const int rows = g_chatOpen ? 12 : 7; float h = rows * lh + 6; ox = 8 * S_; oy = H_ - (150 + h + (g_chatOpen ? 24 : 0)) * S_;
    struct L { std::wstring s; unsigned c; }; std::vector<L> out;
    for (auto& m : g_chat) { if (!g_chatOpen && wall() - g_chatShown > 0 && g_now - m.t > 14) continue; auto v = wrap(m.text, w - 14, [](const std::wstring& s) { return width(s); }); for (size_t k = 0; k < v.size(); k++) out.push_back({(k ? L"   " : L"") + v[k], m.colour}); }
    if (out.empty() && !g_chatOpen) return;
    int mx = std::max(0, (int)out.size() - rows); g_scroll = g_chatOpen ? std::min(g_scroll, mx) : 0; int s = mx - g_scroll, n = std::min(rows, (int)out.size());
    if (g_chatOpen) panel(0, 0, w, h + 24); else box(0, (rows - n) * lh, w, n * lh + 6, 0x70101318);
    for (int k = 0; k < n; k++) text(7, 3 + (g_chatOpen ? k : rows - n + k) * lh, w - 10, lh, out[s + k].s, out[s + k].c);
    if (g_chatOpen) { box(3, h, w - 6, 21, 0xFF2A2E38); std::wstring in = g_input; while (in.size() > 1 && width(L"Say: " + in + L"_") > w - 20) in.erase(0, 1); text(8, h, w - 14, 21, L"Say: " + in + (fmod(wall(), 1.0) < .55 ? L"_" : L""), 0xFFFFFFFF); }
}
static unsigned rarity(const ItemInfo& f) { return f.legendary ? 0xFFFF6A3C : f.unique ? 0xFFFFC040 : f.magic ? 0xFF78B4FF : f.socketable ? 0xFFC890FF : 0xFFE0E0E0; }
static void column(float x, const std::wstring& title, Obj* ch, bool mine, int& page) {
    std::vector<eng::SlotRef> v; int fr = 0; eng::items(ch, v, &fr); std::vector<eng::SlotRef> u;
    for (auto& s : v) if (!mine || s.container != eng::C_BODY) u.push_back(s); std::stable_sort(u.begin(), u.end(), [](auto& a, auto& b) { return a.container < b.container; });
    const int R = 14; int pages = std::max(1, ((int)u.size() + R - 1) / R); page = std::max(0, std::min(page, pages - 1)); text(x, 50, 236, 18, title + L"  (" + std::to_wstring(fr) + L" free)", 0xFFFFD98A);
    for (int k = 0; k < R; k++) { size_t n = page * R + k; float y = 70 + k * 19.f; bool has = n < u.size(), o = has && over(x, y, 236, 18); box(x, y, 236, 18, o ? 0xC05A5238 : 0x90282C34); if (!has) continue;
        ItemInfo f = info(u[n].item); bool worn = u[n].container == eng::C_BODY; text(x + 5, y, 176, 18, fit(eng::itemName(u[n].item), 172), rarity(f)); text(x + 180, y, 51, 18, worn ? L"worn" : f.quest ? L"quest" : std::to_wstring(eng::sellValue(u[n].item)) + L"g", 0xFF9A9A9A, 2); hot(x, y, 236, 18, mine ? A_GIVE : A_TAKE, (int)(size_t)u[n].item); }
    if (pages > 1) { button(x, 338, 30, 18, L"<", mine ? A_PREVR : A_PREVL, 0); text(x + 32, 338, 172, 18, std::to_wstring(page + 1) + L" / " + std::to_wstring(pages), 0xFFB0B0B0, 1); button(x + 206, 338, 30, 18, L">", mine ? A_NEXTR : A_NEXTL, 0); }
}
static void drawTrade(Obj* pl) {
    if (g_trade >= 0 && !g_c[g_trade].ch) { g_trade = -1; for (int i = 0; i < NUM; i++) if (g_c[i].ch) { g_trade = i; break; } } if (g_trade < 0) return;
    const float w = 500, h = 390; ox = floorf((W_ - w * S_) / 2); oy = 120 * S_; panel(0, 0, w, h); text(10, 3, 330, 20, std::wstring(L"Trading with ") + persona(g_trade).name + L"  -  click an item to hand it over", 0xFFFFE6B0); button(w - 26, 4, 21, 18, L"X", A_CLOSETRADE, 0);
    float x = 8; for (int i = 0; i < NUM; i++) if (g_c[i].ch) { button(x, 26, 78, 19, persona(i).name, A_TAB, i, i == g_trade); x += 81; }
    column(8, std::wstring(persona(g_trade).name) + L"'s gear", g_c[g_trade].ch, false, g_pageL); column(256, L"Your bag", pl, true, g_pageR);
    button(8, 362, 116, 21, L"Take everything", A_TAKEALL, 0); button(128, 362, 116, 21, L"Sell their junk", A_SELL, 0); text(256, 362, 236, 21, L"Upgrades are put on automatically.", 0xFF909090, 2);
}
static void hideAll() { if (g_root && !g_hidden && present("TC_Root")) ce::C<void>(ce::WVisible, g_root, 0); g_hidden = true; g_hot.clear(); g_panels.clear(); g_chatOpen = false; g_trade = -1; }
static void frame() {
    if (!ce::ok || g_failed) return;
    if (!inGame()) { hideAll(); return; }
    if (!ensureRoot()) return; if (g_hidden) { ce::C<void>(ce::WVisible, g_root, 1); g_hidden = false; }
    g_hot.clear(); g_panels.clear(); g_ni = g_nt = 0; if (!g_chat.empty()) g_chatShown = 0;
    if (g_showPanel) drawParty(); drawChat(); drawTrade(eng::player());
    for (size_t i = g_ni; i < g_img.size(); i++) if (g_img[i].vis) { ce::C<void>(ce::WVisible, g_img[i].w, 0); g_img[i].vis = false; }
    for (size_t i = g_nt; i < g_txt.size(); i++) if (g_txt[i].vis) { ce::C<void>(ce::WVisible, g_txt[i].w, 0); g_txt[i].vis = false; }
}
static void act(int a, int arg) {
    unsigned one = 1u << (arg & 3);
    switch (a) {
    case A_RECRUIT: order(V_RECRUIT, one, true); break; case A_RECRUITALL: order(V_RECRUIT, 15, false); break; case A_FOLLOW: order(V_FOLLOW, one, true); break; case A_HOLD: order(V_HOLD, one, true); break; case A_EXPLORE: order(V_EXPLORE, one, true); break;
    case A_PASSIVE: order(g_c[arg].passive ? V_AGGRESSIVE : V_PASSIVE, one, true); break; case A_BAG: if (g_trade == arg) g_trade = -1; else uiOpenTrade(arg); break;
    case A_ALLFOLLOW: order(V_FOLLOW, 15, false); break; case A_ALLEXPLORE: order(V_EXPLORE, 15, false); break; case A_ATTACK: order(V_ATTACK, 15, false); break; case A_HIDE: g_showPanel = false; sys(L"Panel hidden. Press " + std::wstring(1, (wchar_t)g_set.panelKey) + L" to bring it back."); break;
    case A_CLOSETRADE: g_trade = -1; break; case A_TAKE: tradeMove(g_trade, (Obj*)(size_t)arg, false); break; case A_GIVE: tradeMove(g_trade, (Obj*)(size_t)arg, true); break; case A_TAKEALL: takeAll(g_trade); break; case A_SELL: sellJunk(g_trade, true); break;
    case A_TAB: uiOpenTrade(arg); break; case A_PREVL: g_pageL--; break; case A_NEXTL: g_pageL++; break; case A_PREVR: g_pageR--; break; case A_NEXTR: g_pageR++; break;
    case A_LOOT: { static const Verb n[] = {V_LOOT_GOLD, V_LOOT_MAGIC, V_LOOT_ALL, V_LOOT_OFF}; order(n[g_loot], 15, false); break; } }
}
static bool inside(const std::vector<Hot>& v, float x, float y) { for (auto& h : v) if (x >= h.x0 && x < h.x1 && y >= h.y0 && y < h.y1) return true; return false; }
static bool typingElsewhere() {                                     // the game's own text boxes (naming a pet, searching, chat) keep their keys
    ce::Win* s = ce::sheet(); ce::Win* a = s ? ce::C<ce::Win*>(ce::WActive, s) : nullptr; if (!a) return false; ce::Str e("Editbox"), m("MultiLineEditbox");
    return ce::C<bool>(ce::WClass, a, (void*)e.b) || ce::C<bool>(ce::WClass, a, (void*)m.b);
}
static bool message(UINT m, WPARAM wp, LPARAM lp) {                 // true = ours, the game never sees it
    if (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST && m != WM_MOUSEWHEEL) { RECT r; GetClientRect(g_wnd, &r); if (r.right > 0 && r.bottom > 0) { g_mx = GET_X_LPARAM(lp) * W_ / r.right; g_my = GET_Y_LPARAM(lp) * H_ / r.bottom; } }
    switch (m) {
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK:
        if (inside(g_panels, g_mx, g_my)) { g_mouseCap = true; if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK) { for (size_t i = 0; i < g_hot.size(); i++) { Hot h = g_hot[i]; if (g_mx >= h.x0 && g_mx < h.x1 && g_my >= h.y0 && g_my < h.y1) { act(h.act, h.arg); break; } } } return true; }
        g_worldDrag = true; return false;
    case WM_LBUTTONUP: case WM_RBUTTONUP: g_worldDrag = false; if (g_mouseCap) { g_mouseCap = false; return true; } return false;
    case WM_MOUSEWHEEL: if (inside(g_panels, g_mx, g_my)) { int d = GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 1 : -1; if (g_trade >= 0 && g_my < H_ * .7f && g_mx > 250 * S_) (g_mx < W_ / 2 ? g_pageL : g_pageR) -= d; else g_scroll = std::max(0, g_scroll + d * 2); return true; } return false;
    case WM_KILLFOCUS: g_mouseCap = g_worldDrag = false; return false;
    case WM_CHAR: if (g_eatChar) { g_eatChar = false; return true; } if (g_chatOpen) { if (wp >= 32 && wp != 127 && g_input.size() < 200) g_input += (wchar_t)wp; return true; } return false;
    case WM_KEYDOWN:
        if (g_chatOpen) {
            if (wp == VK_ESCAPE) { g_chatOpen = false; g_input.clear(); }
            else if (wp == VK_RETURN) { std::wstring s = g_input; g_input.clear(); g_chatOpen = false; g_scroll = 0; if (!s.empty()) { g_history.push_back(s); g_histPos = (int)g_history.size(); command(narrow(s)); } }
            else if (wp == VK_BACK) { if (!g_input.empty()) g_input.pop_back(); }
            else if (wp == VK_UP && g_histPos > 0) g_input = g_history[--g_histPos]; else if (wp == VK_DOWN && g_histPos < (int)g_history.size()) { g_histPos++; g_input = g_histPos < (int)g_history.size() ? g_history[g_histPos] : L""; }
            else if (wp == VK_PRIOR) g_scroll += 6; else if (wp == VK_NEXT) g_scroll = std::max(0, g_scroll - 6);
            return true; }
        g_eatChar = false; if (lp & (1 << 30)) return false;
        if (((int)wp != g_set.talkKey && (int)wp != g_set.panelKey && (int)wp != g_set.attackKey && wp != VK_ESCAPE) || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0 || typingElsewhere()) return false;
        if (wp == VK_ESCAPE && g_trade >= 0) { g_trade = -1; return true; }
        if ((int)wp == g_set.talkKey) { g_chatOpen = true; g_eatChar = true; g_input.clear(); g_scroll = 0; return true; }
        if ((int)wp == g_set.panelKey) { g_showPanel = !g_showPanel; g_eatChar = true; return true; }
        if ((int)wp == g_set.attackKey) { g_eatChar = true; order(V_ATTACK, 15, false); return true; } return false;
    case WM_KEYUP: return g_chatOpen; }
    return false;
}
static int g_faults = 0;
static int filter(EXCEPTION_POINTERS* e, const char* where) { g_faults++; logf("fault %08x at %08x in %s (%d)", e->ExceptionRecord->ExceptionCode, (u32)e->ExceptionRecord->ExceptionAddress - eng::D, where, g_faults); if (g_faults > 5) { g_failed = true; logf("interface switched off after repeated faults"); } return EXCEPTION_EXECUTE_HANDLER; }
static void safeFrame() { __try { frame(); } __except (filter(GetExceptionInformation(), "ui")) { g_hot.clear(); g_panels.clear(); } }
static bool safeMessage(UINT m, WPARAM w, LPARAM l) { __try { return !g_failed && inGame() && !g_hidden && message(m, w, l); } __except (filter(GetExceptionInformation(), "input")) { return false; } }
static const UINT_PTR TIMER = 0x54434f4d;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_TIMER && w == TIMER) { safeFrame(); return 0; }
    if ((m >= WM_KEYFIRST && m <= WM_KEYLAST) || (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) || m == WM_KILLFOCUS) if (safeMessage(m, w, l)) return 0;
    return IsWindowUnicode(h) ? CallWindowProcW(g_prev, h, m, w, l) : CallWindowProcA(g_prev, h, m, w, l);
}
static SHORT(WINAPI* g_gaks)(int); static SHORT WINAPI gaks(int k) {  // the game polls mouse and modifier keys directly
    if (!g_hidden && !g_failed) { if ((k == VK_LBUTTON || k == VK_RBUTTON) && (g_mouseCap || (!g_worldDrag && inside(g_panels, g_mx, g_my)))) return 0; if (g_chatOpen && k > 6) return 0; }
    return g_gaks(k);
}
static BOOL CALLBACK pick(HWND h, LPARAM p) { RECT r; if (IsWindowVisible(h) && !GetWindow(h, GW_OWNER) && GetClientRect(h, &r) && r.right > 300) { *(HWND*)p = h; return FALSE; } return TRUE; }
void uiInit() {                                                     // called from the first in-game frame, on the game's main thread
    static int tries = 0; if (g_ready || g_failed || tries > 200) return; tries++; QueryPerformanceFrequency(&g_f);
    if (!ce::ok && !ce::load()) { g_failed = true; return; }
    HWND h = nullptr; EnumThreadWindows(GetCurrentThreadId(), pick, (LPARAM)&h); if (!h) return; g_wnd = h;
    if (!eng::hookImport(GetModuleHandleW(nullptr), "USER32.dll", "GetAsyncKeyState", (void*)gaks, (void**)&g_gaks)) logf("GetAsyncKeyState hook failed; clicks on panels may also move the character");
    g_prev = (WNDPROC)(IsWindowUnicode(h) ? SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)proc) : SetWindowLongPtrA(h, GWLP_WNDPROC, (LONG_PTR)proc)); SetTimer(h, TIMER, 50, nullptr); g_ready = true; logf("interface ready on window %p", h);
}
#ifdef TC_TEST
FARPROC* uiTestFns() { ce::ok = true; QueryPerformanceFrequency(&g_f); return ce::f; } void uiTestWindow(HWND w) { g_wnd = w; g_ready = true; } void uiTestFrame() { safeFrame(); } bool uiTestMsg(UINT m, WPARAM w, LPARAM l) { return safeMessage(m, w, l); } int uiTestFaults() { return g_faults; } int uiTestCount() { return ce::N; } SHORT uiTestKeys(int k) { if (!g_gaks) g_gaks = GetAsyncKeyState; return gaks(k); }
#endif
void uiShutdown() { if (g_ready && IsWindow(g_wnd)) KillTimer(g_wnd, TIMER); g_failed = true; }
