#include "gpg/Log.h"
#include <cstdlib>
static std::string L_text() { return gpg::LOG_HistoryText(); }
static void L_start() { gpg::LOG_StartHistory(); }
static bool ScriptLine(int, int, const std::string&, const std::vector<std::string>&, int);
static bool L_replay() {
    struct Sink : gpg::LogTarget {
        void OnMessage(int cat, const std::string& msg,
                       const std::vector<std::string>& scopes, int prev) override {
            ScriptLine(0, cat, msg, scopes, prev);
        }
    } sink;
    return gpg::LOG_ReplayHistory(sink);
}
static gpg::LogContext* scopes[6];
static void L_open(int i, const char* name) { scopes[i] = new gpg::LogContext(name); }
static void L_close(int i) { delete scopes[i]; scopes[i] = nullptr; }
static void L_write(int cat, const char* text) { gpg::LOG_Write(cat, text); }
#include "history_script.inc"

int main(int argc, char** argv) {
    if (!gpg::LOG_HistoryText().empty()) return 2;
    const int result = RunScript(argc > 1 ? atoi(argv[1]) : 10000);
    if (gpg::LOG_HistoryText().empty()) return 3;
    return result;
}
