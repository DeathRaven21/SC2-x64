// port64_gpglog.exe: runs tests/gpglog_script.inc against the 64-bit port of the gpg log.
#include "gpg/Log.h"
#include <cstdlib>
#include <string>
#include <vector>

static bool ScriptLine(int target, int category, const std::string& text, const std::vector<std::string>& context, int previous);
struct TestTarget : gpg::LogTarget {
    int mIndex = 0;
    void OnMessage(int category, const std::string& text, const std::vector<std::string>& context, int previous) override {
        if (ScriptLine(mIndex, category, text, context, previous)) gpg::GetLogBuffer()->RemoveTarget(this);
    }
};
static TestTarget g_targets[4];
static gpg::LogContext* g_scopes[6];
static void L_attach(int i) { g_targets[i].mIndex = i; gpg::GetLogBuffer()->AddTarget(&g_targets[i]); }
static void L_detach(int i) { gpg::GetLogBuffer()->RemoveTarget(&g_targets[i]); }
static void L_open(int s, const char* name) { g_scopes[s] = new gpg::LogContext(name); }
static void L_close(int s) { delete g_scopes[s]; g_scopes[s] = nullptr; }
static void L_write(int category, const char* text) { gpg::LOG_Write(category, text); }
static void L_printf(int category, const char* format, const char* s, int v) { gpg::LOG_Printf(category, format, s, v); }
static void L_printf1(const char* format, int v, const char* s) { gpg::LOG_Printf(format, v, s); }

#include "gpglog_script.inc"

int main(int argc, char** argv) { int r = RunScript(argc > 1 ? atoi(argv[1]) : 20000); fflush(stdout); _exit(r); }
