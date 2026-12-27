// True Companions - optional free-form conversation through a model running on this computer (Ollama).
// Off by default. Only ever talks to 127.0.0.1, on a worker thread, and never blocks the game.
#include "plugin.h"
#include <winhttp.h>
#include <mutex>
#include <thread>
#include <atomic>
struct Reply { int who; std::string text; bool ok; };
static std::mutex g_m; static std::vector<Reply> g_out; static std::atomic<bool> g_busy{false};
static std::string esc(const std::string& s) { std::string o; for (unsigned char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c < 32) o += ' '; else o += c; } return o; }
std::string llmExtract(const std::string& j) {                      // value of the first "content" string
    size_t i = j.find("\"content\""); if (i == std::string::npos) return ""; i = j.find('"', j.find(':', i)); if (i == std::string::npos) return ""; std::string o;
    for (i++; i < j.size() && j[i] != '"'; i++) { if (j[i] != '\\') { o += j[i]; continue; } if (++i >= j.size()) break;
        if (j[i] == 'n' || j[i] == 't' || j[i] == 'r') o += ' '; else if (j[i] == 'u' && i + 4 < j.size()) { wchar_t w = (wchar_t)strtoul(j.substr(i + 1, 4).c_str(), 0, 16); i += 4; if (w >= 32) o += narrow(std::wstring(1, w)); } else o += j[i]; }
    while (!o.empty() && o[0] == ' ') o.erase(0, 1); if (o.size() > 220) { size_t e = o.find_last_of(".!?", 220); o = o.substr(0, e == std::string::npos || e < 40 ? 220 : e + 1); } return o;
}
static std::string post(const std::string& body, int port) {
    std::string r; HINTERNET s = WinHttpOpen(L"TrueCompanions", WINHTTP_ACCESS_TYPE_NO_PROXY, 0, 0, 0), c = 0, q = 0; if (!s) return r; WinHttpSetTimeouts(s, 2000, 2000, 5000, 30000);
    if ((c = WinHttpConnect(s, L"127.0.0.1", (INTERNET_PORT)port, 0)) && (q = WinHttpOpenRequest(c, L"POST", L"/api/chat", 0, 0, 0, 0)) && WinHttpSendRequest(q, L"Content-Type: application/json\r\n", (DWORD)-1, (void*)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0) && WinHttpReceiveResponse(q, 0)) {
        char b[4096]; DWORD n; while (r.size() < 65536 && WinHttpReadData(q, b, sizeof b, &n) && n) r.append(b, n); }
    if (q) WinHttpCloseHandle(q); if (c) WinHttpCloseHandle(c); WinHttpCloseHandle(s); return r;
}
void llmAsk(int who, const std::string& text, const std::string& situation) {
    if (g_busy.exchange(true)) { sayLine(who, brain::S_CHAT); return; }
    static const char* P[] = {"Korrin, a gruff, fearless Berserker who thinks in terms of hunting", "Lyra, a witty, bookish Embermage", "Brandt, a steady, dry-humoured Engineer", "Vessa, a laconic, teasing Outlander archer"};
    std::string sysp = std::string("You are ") + P[who] + ", an adventurer in the world of Torchlight II. " + situation + " Reply in character with one short spoken sentence. No narration, no quotes.";
    std::string body = "{\"model\":\"" + esc(g_set.llmModel) + "\",\"stream\":false,\"options\":{\"num_predict\":60},\"messages\":[{\"role\":\"system\",\"content\":\"" + esc(sysp) + "\"},{\"role\":\"user\",\"content\":\"" + esc(text) + "\"}]}";
    int port = g_set.llmPort; std::thread([=] { std::string t = llmExtract(post(body, port)); { std::lock_guard<std::mutex> l(g_m); g_out.push_back({who, t, !t.empty()}); } g_busy = false; }).detach();
}
void llmPoll() { std::vector<Reply> v; { std::lock_guard<std::mutex> l(g_m); v.swap(g_out); } for (auto& r : v) { if (r.ok) say(r.who, widen(r.text)); else sayLine(r.who, brain::S_CHAT); } }
