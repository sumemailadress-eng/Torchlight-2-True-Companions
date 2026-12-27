// True Companions - engine-independent logic: understanding commands, exploration memory, personality.
// Nothing in this file touches the game, so all of it is covered by tests/test_words.cpp.
#pragma once
#include <string>
#include <vector>
#include <unordered_set>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwctype>

namespace brain {

const int NUM = 4;
struct Persona { const char* key; const wchar_t* unit; const wchar_t* name; const char* cls; bool ranged; unsigned colour; };
inline const Persona& persona(int i) {
    static const Persona P[NUM] = {
        {"korrin", L"TC_KORRIN", L"Korrin", "Berserker", false, 0xFFFF9A5C},
        {"lyra",   L"TC_LYRA",   L"Lyra",   "Embermage", true,  0xFF8CC8FF},
        {"brandt", L"TC_BRANDT", L"Brandt", "Engineer",  false, 0xFFFFD45C},
        {"vessa",  L"TC_VESSA",  L"Vessa",  "Outlander", true,  0xFF9BE88A}};
    return P[i];
}

enum Verb { V_NONE, V_CHAT, V_RECRUIT, V_DISMISS, V_FOLLOW, V_HOLD, V_EXPLORE, V_ATTACK, V_AGGRESSIVE, V_PASSIVE, V_LOOT_ALL,
            V_LOOT_MAGIC, V_LOOT_GOLD, V_LOOT_OFF, V_LOOT_NOW, V_TRADE, V_GIVE, V_SELL, V_EQUIP, V_HEAL, V_STATUS, V_HELP, V_COMEHERE,
            V_HELLO, V_THANKS, V_JOKE, V_WHERE, V_CHESTS_ON, V_CHESTS_OFF };
struct Command { Verb verb = V_NONE; unsigned who = 0; bool named = false; };

inline std::string lower(const std::string& s) {
    std::string o; bool sp = true;
    for (unsigned char c : s) {
        if (c == '\'' ) continue;                                  // don't -> dont
        if (isalnum(c) || c >= 128) { o += (char)tolower(c); sp = false; }
        else if (!sp) { o += ' '; sp = true; }
    }
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o;
}
// phrase match on whole words; a trailing * matches any word ending
inline bool has(const std::string& t, const char* phrase) {
    std::string p = phrase; bool stem = p.back() == '*'; if (stem) p.pop_back();
    for (size_t i = t.find(p); i != std::string::npos; i = t.find(p, i + 1))
        if ((i == 0 || t[i-1] == ' ') && (stem || i + p.size() == t.size() || t[i+p.size()] == ' ')) return true;
    return false;
}
inline bool any(const std::string& t, std::initializer_list<const char*> l) { for (auto p : l) if (has(t, p)) return true; return false; }

inline Command parse(const std::string& text) {
    Command c; std::string t = lower(text);
    if (t.empty()) return c;
    static const char* alias[NUM][5] = {{"korrin", "berserker", "zerker", "korin", nullptr}, {"lyra", "embermage", "mage", "wizard", nullptr},
                                        {"brandt", "engineer", "tank", "brant", nullptr}, {"vessa", "outlander", "archer", "ranger", nullptr}};
    for (int i = 0; i < NUM; i++) for (int k = 0; alias[i][k]; k++) if (has(t, alias[i][k])) { c.who |= 1u << i; c.named = true; }
    if (any(t, {"except", "but not"}) && c.named) c.who = ~c.who & 15;
    else if (!c.named || any(t, {"everyone", "everybody", "all of you", "you all", "yall"})) c.who = 15;
    struct Rule { Verb v; std::initializer_list<const char*> p; };
    // order matters: negatives and specific phrases first
    static const Rule R[] = {
        {V_HELP, {"help", "commands", "what can you do"}},
        {V_CHESTS_OFF, {"leave the chest*", "leave chest*", "dont open*", "stop opening*", "chests off", "dont touch the chest*", "no chests"}},
        {V_CHESTS_ON, {"open chest*", "open the chest*", "open any chest*", "open all chest*", "open that chest", "open everything", "chests on"}},
        {V_LOOT_OFF, {"stop looting", "dont loot", "no loot*", "loot off", "leave the loot", "loot nothing", "dont pick*"}},
        {V_LOOT_NOW, {"loot now", "loot this", "loot here", "pick that up", "pick it up", "pick this up", "grab that", "grab the loot", "grab this", "clean up"}},
        {V_LOOT_ALL, {"loot everything", "loot all", "pick up everything", "grab everything", "loot on"}},
        {V_LOOT_MAGIC, {"magic items", "magic only", "only magic", "loot magic", "loot rare*", "loot good", "loot blue*", "good stuff only", "only magic", "loot upgrade*"}},
        {V_LOOT_GOLD, {"loot gold", "gold only", "only gold", "just gold", "loot potions"}},
        {V_PASSIVE, {"passive", "dont attack", "dont fight", "stop attacking", "stop fighting", "hold fire", "cease fire", "no fighting", "stand down"}},
        {V_AGGRESSIVE, {"aggressive", "fight back", "weapons free", "fight freely", "defend*", "fight", "go wild"}},
        {V_DISMISS, {"dismiss", "go home", "leave the party", "leave party", "youre fired", "goodbye", "get lost", "disband"}},
        {V_RECRUIT, {"recruit", "summon", "hire", "join*", "invite", "bring in", "spawn"}},
        {V_SELL, {"sell"}},
        {V_GIVE, {"give me", "hand over", "hand me", "gimme", "give everything", "give it"}},
        {V_EQUIP, {"equip*", "gear up", "wear", "upgrade your", "best gear", "put on"}},
        {V_TRADE, {"trade", "bag*", "inventory", "swap", "barter", "backpack", "whatcha got", "what do you have", "show me your"}},
        {V_HEAL, {"heal*", "i need health", "patch me up", "medic"}},
        {V_EXPLORE, {"explore", "exploring", "scout*", "look around", "wander*", "roam*", "clear the map", "clear the level", "clear this", "search*", "find the exit", "go ahead", "split up"}},
        {V_HOLD, {"hold", "stay", "wait*", "stop", "stand still", "guard", "dont move", "freeze", "halt"}},
        {V_COMEHERE, {"come here", "get over here", "to me", "teleport*", "regroup", "come back", "back to me"}},
        {V_FOLLOW, {"follow*", "with me", "come on", "come along", "come", "lets go", "move out", "on me", "stick with me"}},
        {V_ATTACK, {"attack", "kill*", "get him", "get it", "get them", "focus", "charge", "sic em", "take it down", "take him down", "smash"}},
        {V_WHERE, {"where are you", "where is everyone", "where are they", "where is", "wheres"}},
        {V_STATUS, {"status", "report", "how are you", "hows it going", "you ok", "you alright", "level"}},
        {V_LOOT_NOW, {"loot"}},
        {V_THANKS, {"thanks", "thank you", "thx", "ty", "good job", "nice work", "well done", "nice one", "great job", "good work"}},
        {V_HELLO, {"hello", "hi", "hey", "yo", "greetings", "sup", "good morning", "good evening"}},
        {V_JOKE, {"joke", "tell me something", "story", "sing*", "bored"}},
    };
    for (auto& r : R) if (any(t, r.p)) { c.verb = r.v; return c; }
    c.verb = V_CHAT; return c;
}

// ------------------------------------------------------------------ exploration memory
// "Vessa, explore and loot everything" is two orders for Vessa. Splits only when every part is an order by itself.
inline std::vector<Command> parseAll(const std::string& text) {
    std::string t = text; std::vector<Command> out; Command whole = parse(text);
    for (const char* sep : {" and then ", " then ", " and ", ", ", ". ", "; "}) for (size_t p; (p = lower(t).size() == t.size() ? lower(t).find(sep) : t.find(sep)) != std::string::npos;) t.replace(p, strlen(sep), "\n");
    size_t i = 0; Command last;
    while (i <= t.size()) {
        size_t e = t.find('\n', i); if (e == std::string::npos) e = t.size(); Command c = parse(t.substr(i, e - i)); i = e + 1;
        if (c.verb == V_NONE) continue;
        if (c.verb == V_CHAT) { if (c.named) { last = c; continue; } return {whole}; }          // a bare name addresses whoever comes next
        if (!c.named && last.named) { c.who = last.who; c.named = true; }
        last = c; out.push_back(c);
    }
    if (out.size() < 2) return {whole}; return out;
}

struct P2 { float x, z; };
inline float dist(P2 a, P2 b) { float x = a.x - b.x, z = a.z - b.z; return sqrtf(x * x + z * z); }

class Explorer {                                                    // one per level, shared by every scouting companion
public:
    static float cell() { return 6.0f; }
    void reset() { seen.clear(); bad.clear(); frontier.clear(); trail.clear(); }
    static int64_t key(P2 p) { return ((int64_t)(int)floorf(p.x / cell()) << 32) ^ (uint32_t)(int)floorf(p.z / cell()); }
    void visit(P2 p) {
        for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) seen.insert(key({p.x + i * cell(), p.z + j * cell()}));
        if (trail.empty() || dist(trail.back(), p) > 8.0f) { trail.push_back(p); if (trail.size() > 4000) trail.erase(trail.begin(), trail.begin() + 1000); }
    }
    bool visited(P2 p) const { return seen.count(key(p)) != 0; }
    void block(P2 p) { bad.insert(key(p)); }
    bool blocked(P2 p) const { return bad.count(key(p)) != 0; }
    size_t cells() const { return seen.size(); }
    enum Result { NONE, FOUND, RETRY };                             // RETRY: ran out of ground checks this time, ask again
    // walkable(P2 want, P2& got): snaps to standable ground near `want`; false when there is none. It is expensive, so at most
    // `budget` checks are made per call. others: destinations taken by other scouts, so the group spreads out.
    template <class F> Result next(P2 from, P2 heading, const std::vector<P2>& others, F walkable, P2& out, int budget = 14) {
        float best = -1e9f; bool ok = false, skipped = false;
        static const float radii[] = {12.f, 20.f, 30.f};
        for (int n = 0; n < 48; n++) {
            int k = (n * 5 + turn) % 16; float r = radii[n / 16], th = k * 6.2831853f / 16; P2 w = {from.x + cosf(th) * r, from.z + sinf(th) * r}, g;
            if (visited(w) || blocked(w)) continue;
            if (budget-- <= 0) { skipped = true; break; }
            if (!walkable(w, g) || dist(w, g) > 5.0f || visited(g)) { block(w); continue; }
            float s = 0; for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) if (!visited({g.x + i * cell(), g.z + j * cell()})) s += 1;
            s -= r * 0.35f; s += (cosf(th) * heading.x + sinf(th) * heading.z) * 5.0f;      // keep going the way we were going
            for (auto& o : others) { float d = dist(o, g); if (d < 30) s -= (30 - d) * 0.8f; }
            frontier.push_back(g);
            if (s > best) { best = s; out = g; ok = true; }
        }
        turn = (turn + 3) % 16;
        if (ok) return FOUND;
        if (skipped) return RETRY;
        float bd = 1e9f;                                            // nothing new nearby: nearest remembered opening
        std::vector<P2> keep;
        for (auto& f : frontier) if (!visited(f) && !blocked(f)) {
            keep.push_back(f); float d = dist(f, from); for (auto& o : others) if (dist(o, f) < 15) d += 40;
            if (d < bd) { bd = d; out = f; ok = true; }
        }
        frontier.swap(keep); return ok ? FOUND : NONE;
    }
    // walking a long way back: the farthest breadcrumb within `reach` that gets us closer to `goal`
    bool breadcrumb(P2 from, P2 goal, float reach, P2& out) const {
        float bd = dist(from, goal) - 3; bool ok = false;
        for (auto& t : trail) if (dist(t, from) <= reach && dist(t, from) > 4 && dist(t, goal) < bd) { bd = dist(t, goal); out = t; ok = true; }
        return ok;
    }
private:
    std::unordered_set<int64_t> seen, bad; std::vector<P2> frontier, trail; int turn = 0;
};

// ------------------------------------------------------------------ word wrap (measured by the caller)
template <class M> std::vector<std::wstring> wrap(const std::wstring& s, float width, M measure) {
    std::vector<std::wstring> L; std::wstring line; size_t i = 0;
    while (i < s.size()) {
        size_t e = s.find(L' ', i); if (e == std::wstring::npos) e = s.size();
        std::wstring w = s.substr(i, e - i); i = e + 1;
        while (measure(w) > width && w.size() > 1) {                // a single word wider than the window
            size_t n = w.size() - 1; while (n > 1 && measure(w.substr(0, n)) > width) n--;
            if (!line.empty()) { L.push_back(line); line.clear(); }
            L.push_back(w.substr(0, n)); w = w.substr(n);
        }
        std::wstring t = line.empty() ? w : line + L" " + w;
        if (!line.empty() && measure(t) > width) { L.push_back(line); line = w; } else line = t;
    }
    if (!line.empty() || L.empty()) L.push_back(line);
    return L;
}

// ------------------------------------------------------------------ personality
enum Say { S_JOIN, S_LEAVE, S_FOLLOW, S_HOLD, S_EXPLORE, S_ATTACK, S_NOTARGET, S_PASSIVE, S_AGGRO, S_LOOT, S_DOWN, S_UP, S_HELLO, S_THANKS,
           S_JOKE, S_DONE_EXPLORING, S_UPGRADE, S_FULL, S_KILL, S_LOWPLAYER, S_NEWAREA, S_CHAT, S_CHEST, S_GIFT, S_LOST, S_RARE, S_COUNT };
inline const wchar_t* line(int who, Say s, unsigned r) {
    static const wchar_t* T[NUM][S_COUNT][3] = {
    { /* Korrin */
      {L"Korrin runs with you. Point me at something.", L"My claws are yours.", L"Good. I was getting bored."},
      {L"The hunt goes on without me, then.", L"Call when there is blood to spill.", L"Fine. I walk alone."},
      {L"On your heels.", L"Lead. I hunt beside you.", L"Moving."},
      {L"I'll hold. I won't like it.", L"Nothing passes me.", L"Waiting. Hurry."},
      {L"I'll sniff out whatever's hiding.", L"Finally! Off the leash.", L"I'll find something to fight."},
      {L"MINE!", L"It dies now!", L"Tear it down!"}, {L"Attack what? Show me.", L"I see nothing worth killing.", L"Point first, then I bite."},
      {L"Claws in. For now.", L"You ask a lot of me.", L"Hmph. Fine."}, {L"Good! Let them come.", L"Now we're talking.", L"Claws out!"},
      {L"I'll carry it.", L"Shiny things, understood.", L"I'll grab what I see."},
      {L"Argh! Down... not dead!", L"Cover me! I'm hurt!", L"Bleeding... keep fighting!"}, {L"Back on my feet. Where were we?", L"That only made me angry.", L"Ready for more."},
      {L"Hrm. Hello.", L"What needs killing?", L"You called?"}, {L"Don't get soft on me.", L"Heh. It was a good fight.", L"Buy me an ale."},
      {L"Why did the varkolyn cross the road? It didn't. I was there.", L"I once ate a whole armadax. The shell was the best part.", L"My wolf tells better jokes."},
      {L"Nothing left here but bones.", L"I've walked it all. Where next?", L"The scent is cold. All explored."},
      {L"This one's sharper. Keeping it.", L"Better. Much better.", L"Now THAT is gear."}, {L"I can't carry any more.", L"Bag's full. Trade or sell!", L"Too much junk."},
      {L"Too slow!", L"Next!", L"Ha! Stay down."}, {L"You're bleeding! Get behind me!", L"Drink something, fool!", L"Fall back! I'll cover you!"},
      {L"New ground. New prey.", L"I smell something ahead.", L"Stay sharp."}, {L"Less talk. More claws.", L"If you say so.", L"Hm."},
      {L"A chest over here!", L"Found a box. You open it.", L"Treasure. Come look."}, {L"I'll put it to use.", L"For me? Hm. Thanks.", L"Good. I'll keep it."},
      {L"Can't get there. On my way back.", L"Lost the trail.", L"Dead end."}, {L"Look at this one!", L"Now that is a trophy!", L"Something special here!"} },
    { /* Lyra */
      {L"Lyra, at your service. Mind the sparks.", L"The Order owes you one. I'll come along.", L"Lovely. Let me fetch my staff."},
      {L"Do try to stay alive without me.", L"I'll be in the library.", L"Farewell, then. Call any time."},
      {L"Right behind you.", L"After you. I insist.", L"Coming."}, {L"I'll wait here. Quietly glowing.", L"Holding position.", L"I'll keep watch."},
      {L"I'll map it out.", L"Oh good, a research trip.", L"Exploring. Try not to miss me."},
      {L"Burning it now!", L"Target acquired.", L"Stand clear!"}, {L"Which one? They all look flammable.", L"I need a target.", L"Hover over something first?"},
      {L"I'll keep my spells to myself.", L"Restraint. How novel.", L"No fire. Understood."}, {L"Gladly. Everything burns eventually.", L"Weapons, or rather spells, free.", L"With pleasure."},
      {L"I'll collect the interesting bits.", L"I'll pick things up.", L"Curating the loot."},
      {L"Ow! I need a moment!", L"I'm down! A little help?", L"That... was not in the textbook!"}, {L"Right. Where was I? Fire, yes.", L"Recovered. Mostly.", L"Back in action."},
      {L"Hello there!", L"Yes? I was reading.", L"Good to see you."}, {L"You're quite welcome.", L"Any time.", L"All in a day's sorcery."},
      {L"I'd tell you an ember joke, but it might catch.", L"What do you call a cold Embermage? Unemployed.", L"Alchemists. That's the whole joke."},
      {L"Survey complete. Nothing left unmapped.", L"I believe that's all of it.", L"Every corner accounted for."},
      {L"Oh, this is an improvement.", L"This hums nicely. I'm keeping it.", L"Upgraded!"}, {L"My satchel is full.", L"I can't carry another thing.", L"Shall we sell some of this?"},
      {L"And that's thermodynamics.", L"Reduced to ash.", L"Next specimen, please."}, {L"You're hurt! Hold on, I'll mend you!", L"Careful! You're badly wounded!", L"Healing you, stand still!"},
      {L"Fascinating. The ember flows are different here.", L"Somewhere new. Notebook ready.", L"Do you feel that?"}, {L"Is that so?", L"Go on, I'm listening.", L"An interesting theory."},
      {L"There's a chest here.", L"I found a container. Yours to open.", L"Ooh, a chest!"}, {L"How thoughtful!", L"Thank you, I'll use it well.", L"Oh, for me?"},
      {L"I can't reach that. Coming back.", L"That way is blocked.", L"No path. Rerouting."}, {L"Now this is a rare one!", L"Come and see this!", L"Extraordinary!"} },
    { /* Brandt */
      {L"Brandt reporting. Hammer's ready.", L"Aye, I'll stand in front.", L"Tools packed. Let's work."},
      {L"I'll be at the forge.", L"Aye. Good working with you.", L"Off duty, then."},
      {L"Marching.", L"Right with you.", L"Aye, moving."}, {L"Holding the line.", L"Dug in. Nobody gets by.", L"I'll stand guard."},
      {L"I'll scout ahead, steady-like.", L"Surveying the site.", L"Aye, I'll check it over."},
      {L"Hammer time!", L"Bringing it down!", L"On it!"}, {L"Need a target, boss.", L"Hit what, exactly?", L"Nothing in reach."},
      {L"Hammer down.", L"Aye, no swinging.", L"Standing by."}, {L"Good. I've nails to drive.", L"Aye! Let 'em have it.", L"Swinging freely."},
      {L"I'll haul it.", L"Never waste good parts.", L"Salvage duty, aye."},
      {L"Armour's breached!", L"I'm down! Need repairs!", L"Took a bad one!"}, {L"Patched up. Good as new.", L"Repairs done.", L"Back to work."},
      {L"Hail.", L"Boss.", L"Aye?"}, {L"Just doing the job.", L"Aye, team effort.", L"Pleasure."},
      {L"Measure twice, smash once.", L"My other hammer is a bigger hammer.", L"An Embermage walked into a boiler room. We're still sweeping."},
      {L"Site's fully surveyed.", L"All checked, boss.", L"That's the lot. Nothing left."},
      {L"Solid work, this. I'll take it.", L"Better plating. Good.", L"An upgrade. Nice rivets."}, {L"Load limit reached.", L"Pack's full, boss.", L"Can't haul any more."},
      {L"Flattened.", L"Another job done.", L"That'll hold. Or not."}, {L"Boss! You're coming apart!", L"Get behind me, now!", L"Potion! Now!"},
      {L"New site. Watch your footing.", L"I'll take point if you want.", L"Structure looks sound. Mostly."}, {L"Aye.", L"Couldn't say.", L"Sounds about right."},
      {L"Chest here, boss.", L"Found a strongbox.", L"There's a crate worth opening."}, {L"Fine craftsmanship. Thanks, boss.", L"I'll look after it.", L"Aye, that'll do nicely."},
      {L"Way's blocked. Heading back.", L"Can't get through there.", L"No way in."}, {L"Boss, look at the make of this!", L"Masterwork! Over here!", L"You'll want to see this."} },
    { /* Vessa */
      {L"Vessa. I'll watch your back.", L"You lead, I'll shoot.", L"Sure, I've nowhere better to be."},
      {L"Back to the wilds.", L"See you down the road.", L"Watch your own back, then."},
      {L"With you.", L"Lead on.", L"Shadowing you."}, {L"I'll keep an eye out.", L"Staying put.", L"Perched."},
      {L"I'll range ahead.", L"Scouting. Don't wait up.", L"I'll see what's out there."},
      {L"In my sights!", L"Loosing!", L"Got it!"}, {L"Which one?", L"Mark it for me.", L"No target."},
      {L"Bow's down.", L"Holding fire.", L"Quiet as a grave."}, {L"Good, I hate waiting.", L"Arrows free.", L"Open season."},
      {L"I'll take what they drop.", L"Finders keepers. Kidding.", L"Pockets open."},
      {L"I'm hit!", L"Down! Keep them off me!", L"Not... like this!"}, {L"Walked it off.", L"I'm up, I'm up.", L"Lucky shot. Won't happen twice."},
      {L"Hey.", L"Hey yourself.", L"What's up?"}, {L"Don't mention it.", L"You owe me one.", L"Easy shot."},
      {L"I shot an arrow into the air. It hit a merchant. Long story.", L"Two outlanders walk into a camp. Nobody hears them.", L"Ask Brandt about the boiler room."},
      {L"Seen all of it. We're clear.", L"No trail left to follow.", L"Map's done."},
      {L"Lighter, better. Mine now.", L"Nice find. Wearing it.", L"That's a step up."}, {L"Pack's full.", L"No more room.", L"I'm slowing down with all this junk."},
      {L"Clean shot.", L"One less.", L"Never saw it coming."}, {L"You look terrible. Drink something!", L"Get out of there!", L"Fall back, I'll cover you!"},
      {L"Fresh tracks. Lots of them.", L"New place. Keep it quiet.", L"I don't like how still it is."}, {L"Uh-huh.", L"If you say so.", L"Could be."},
      {L"Chest! Over here.", L"Found a stash.", L"Somebody hid something here."}, {L"Oh, nice. Thanks.", L"You shouldn't have. But I'll take it.", L"This'll do."},
      {L"No way through. Doubling back.", L"Trail's cut.", L"Can't get there."}, {L"Whoa. Come look at this.", L"That's worth a fortune!", L"Jackpot!"} } };
    return T[who][s][r % 3];
}

// ------------------------------------------------------------------ loot rules
enum Event { E_OPENED, E_HELPING, E_HELPED, E_FALLEN, E_COUNT };      // chests, rescues and defeat
inline const wchar_t* eventLine(int who, Event e, unsigned r) {
    static const wchar_t* T[NUM][E_COUNT][2] = {
        {{L"Smashed it open. All yours.", L"Chest's open. Smells like gold."}, {L"Hold on! I'm coming!", L"Get up! We're not done!"}, {L"I owe you a kill.", L"Good. I wasn't finished."}, {L"Tell them... I went down biting.", L"The hunt... ends here."}},
        {{L"Open. And only slightly trapped.", L"The lock was more of a suggestion."}, {L"Stay still, I'm on my way!", L"Don't you dare fade out on me!"}, {L"Thank you. That was undignified.", L"Remind me to dodge next time."}, {L"So this is... how the chapter ends.", L"Somebody... save my books."}},
        {{L"Got it open. Come and see.", L"Chest sorted. Mind the hinges."}, {L"I've got you. Hold on.", L"Nobody gets left behind. Coming!"}, {L"Cheers. Knees aren't what they were.", L"Much obliged. Back to work."}, {L"Go on... without me.", L"Hold the line... for me."}},
        {{L"Open. You're welcome.", L"Picked it. Didn't even look."}, {L"On my way. Try not to bleed out.", L"Coming. Stay with me."}, {L"We never speak of this.", L"Fine. One drink. I owe you."}, {L"Missed... the last shot.", L"Told you... I hate dying."}}};
    return T[who][e][r % 2];
}
// containers in the base game that hold loot: chests, racks, remains and loose rocks. Quest chests, doors, gates and levers are left alone.
inline bool lootContainer(const wchar_t* unit) {
    std::wstring u; for (; *unit; unit++) u += (wchar_t)towupper(*unit); auto in = [&](const wchar_t* s) { return u.find(s) != std::wstring::npos; };
    if (in(L"QUEST") || in(L"DOOR") || in(L"GATE") || in(L"SPAWNER") || in(L"BRIDGE") || in(L"TENT")) return false;
    for (auto s : {L"CHEST", L"WEAPON_RACK", L"ARMOR_RACK", L"BOARDS_", L"BONEPILE", L"DEADFATHER", L"DEAD_ADVENTURER", L"DESSICATED", L"_DEAD_TRIGGER", L"SCROLLCABINET", L"SECRET_EYE_STATUE", L"ROCK_LOOTABLE", L"INTERACTABLE_ROCK", L"_ROCK_SNOWY_", L"TUNDRA_PAGODA", L"Z2_SKULL", L"Z2_SUNDIAL", L"WITCH_COOKBOOK"}) if (in(s)) return true;
    return false;
}
// How good a weapon is for a level: 1 = an ordinary weapon of that level. speed evens out slow heavy weapons and quick light ones.
inline float weaponFactor(float weaponDamage, int level, float speed) {
    float ordinary = (21.0f + 4.5f * (level > 1 ? level - 1 : 0)) * speed, f = weaponDamage / ordinary; return f < 0.6f ? 0.6f : f > 2.5f ? 2.5f : f;     // the game's own BASE_WEAPON_DAMAGE curve
}
enum LootRule { LOOT_OFF, LOOT_GOLD, LOOT_MAGIC, LOOT_ALL };
struct ItemInfo { bool gold, potion, quest, equip, magic, unique, legendary, socketable, spell; };
inline bool wants(LootRule r, const ItemInfo& i) {
    if (i.quest || r == LOOT_OFF) return false;                     // never touch quest items
    if (i.gold || i.potion) return true;
    if (r == LOOT_GOLD) return false;
    if (r == LOOT_ALL) return i.equip || i.socketable || i.spell || i.unique || i.legendary;
    return i.magic || i.unique || i.legendary || i.socketable;
}
inline bool sellable(const ItemInfo& i) { return i.equip && !i.quest && !i.unique && !i.legendary && !i.socketable && !i.spell && !i.potion && !i.gold; }
}
