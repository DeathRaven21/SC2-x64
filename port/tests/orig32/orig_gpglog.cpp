// orig32_gpglog.exe: runs tests/gpglog_script.inc against the ORIGINAL gpg log code.
#include "log_fixture.h"

static void L_printf(int category, const char* format, const char* s, int v) { Call(0xb7d210, Regs{}, {static_cast<uint32_t>(category), P(format), P(s), static_cast<uint32_t>(v)}); }
static void L_printf1(const char* format, int v, const char* s) { Call(0xb7d2b0, Regs{}, {P(format), static_cast<uint32_t>(v), P(s)}); }

#include "../gpglog_script.inc"

int main(int argc, char** argv) {
    const char* exe = OriginalPath(argc, argv);
    if (!LoadOriginal(exe)) return 2;
    InitLog();
    if (!Log()) { fprintf(stderr, "the log object was not created\n"); return 3; }
    return RunScript(argc > 1 ? atoi(argv[1]) : 20000);
}
