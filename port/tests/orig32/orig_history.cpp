#include "log_fixture.h"
#include "classic_locale.h"

// Use the original ostringstream and stream operators throughout replay.
static std::string L_text() {
    char* result = nullptr;
    Call(0xb7ea30, {}, {P(&result)});
    std::string text(result ? result : "");
    free(result);
    return text;
}

static void L_start() { Call(0xb7e980); }
static bool L_replay() {
    OTarget target{P(g_vtable), 0, 0};
    Regs r{};
    r.ecx = P(&target);
    return (Call(0xb7ea10, r) & 0xff) != 0;
}
#include "../history_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    ClassicLocale32 locale;
    InitLog();
    if (!Log()) return 3;
    int result = RunScript(argc > 1 ? atoi(argv[1]) : 10000);
    auto* history = *At<OTarget*>(0x18f31f8);
    Regs r{};
    r.ecx = P(history);
    Call(*At<uint32_t>(history->vt), r, {1});
    return result;
}
