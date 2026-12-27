#pragma once
#include "engine.h"
#include "brain.h"
#include <deque>
#include <algorithm>

enum Mode { M_FOLLOW, M_HOLD, M_EXPLORE };
struct Companion {
    Obj* ch = nullptr;                                              // re-validated against the player's pet list every frame
    bool wanted = false;                                            // recruited this session; respawned if the engine loses it
    Mode mode = M_FOLLOW; bool passive = false;
    Vec3 anchor = {}; brain::P2 goal = {}, heading = {1, 0}, lastPos = {}; bool hasGoal = false;
    double goalSince = 0, lastProgress = 0, missingSince = 0, downUntil = 0, orderUntil = 0, lastSpoke = -99, lastRecover = 0, nextThink = 0, farSince = 0, nextGear = 0, lastFull = -999, scoutWait = 0;
    int lastState = 0, exploreFails = 0;
    Obj* lootItem = nullptr; double lootSince = 0; bool lootOnce = false;
    std::vector<std::pair<Obj*, double>> ignore;                    // unreachable targets/items, with expiry
    Obj* prevTarget = nullptr; Obj* chest = nullptr; int helping = -1; float rescue = 0; double nextWeapon = 0; float weapon = 1; float huntHp = 0; double huntSince = 0;
};
struct ChatLine { std::wstring text; unsigned colour; double t; };
struct Settings {
    int talkKey = 'T', panelKey = 'K', attackKey = 'G'; int loot = brain::LOOT_MAGIC; bool overhead = true, barks = true, autoEquip = true, autoRecruit = false, chests = true, defeat = true;
    float uiScale = 1.0f; bool llm = false; std::string llmModel = "llama3.2"; int llmPort = 11434;
};
extern Companion g_c[brain::NUM]; extern Settings g_set; extern std::deque<ChatLine> g_chat; extern double g_now; extern HMODULE g_self;
extern brain::LootRule g_loot;

// ai.cpp
void aiTick(Obj* player, float dt);
bool aiPuppet(Obj* mon);                                            // true: skip the engine's own idle thinking for this companion
bool aiRoams(Obj* mon);
int  companionIndex(Obj* ch);
void command(const std::string& utf8);
void order(brain::Verb v, unsigned who, bool named);
void tradeMove(int who, Obj* item, bool toCompanion);
bool down(int who); void takeAll(int who); void sellJunk(int who, bool speak);
void say(int who, const std::wstring& s, bool chat = true);
void sayLine(int who, brain::Say s, bool chat = true);
void sys(const std::wstring& s, unsigned c = 0xFFB8B8B8);
brain::ItemInfo info(Obj* item);
bool inGame();
std::wstring widen(const std::string& s); std::string narrow(const std::wstring& s);
// ui.cpp
void uiInit(); void uiFrame(); void uiShutdown(); void uiOpenTrade(int who); bool uiChatOpen();
// llm.cpp
void llmAsk(int who, const std::string& text, const std::string& situation); void llmPoll();
