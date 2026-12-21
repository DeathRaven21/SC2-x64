// Differential test script for the gpg log (exe 0xb7ca30 .. 0xb7d2b0): targets, per-thread context scopes, and
// the formatted entry points. One thread. The including file provides the L_ adapters and calls ScriptLine() from
// its targets; a target can ask to be removed from inside its own callback (the "removed while busy" path).
// Not covered: logging from inside a callback (never returns, in the original too) and other threads.
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

static uint32_t g_rng = 0x10661066u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

enum { kTargets = 4, kScopes = 6 };
static bool g_attached[kTargets], g_open[kScopes], g_leaveNext[kTargets];

static bool ScriptLine(int target, int category, const std::string& text, const std::vector<std::string>& context, int previous) {
    printf(" [t%d c%d \"%s\" ctx=", target, category, text.c_str());
    for (const std::string& s : context) printf("%s/", s.c_str());
    printf(" prev=%d]", previous);
    if (g_leaveNext[target]) { g_leaveNext[target] = false; g_attached[target] = false; printf("(leaves)"); return true; }
    return false;
}

static int RunScript(int cases) {
    static const char* const kNames[] = {"Sim", "Load map", "AI", "", "Render frame", "a rather long scope name, longer than sixteen"};
    for (int id = 0; id < cases; id++) {
        printf("case %d", id);
        uint32_t op = Rn(10), t = Rn(kTargets), s = Rn(kScopes);
        if (op == 0) { if (!g_attached[t]) { L_attach(static_cast<int>(t)); g_attached[t] = true; printf(" attach %u", t); } }
        else if (op == 1) { if (g_attached[t]) { L_detach(static_cast<int>(t)); g_attached[t] = false; g_leaveNext[t] = false; printf(" detach %u", t); } }
        else if (op == 2 || op == 3) { if (!g_open[s]) { const char* n = kNames[Rn(6)]; L_open(static_cast<int>(s), n); g_open[s] = true; printf(" open %u %s", s, n); } }
        else if (op == 4) { if (g_open[s]) { L_close(static_cast<int>(s)); g_open[s] = false; printf(" close %u", s); } }
        else if (op == 5) { if (g_attached[t]) { g_leaveNext[t] = true; printf(" t%u will leave", t); } }
        else {
            std::string text; for (uint32_t n = Rn(4) ? Rn(20) : Rn(400); n > 0; n--) text += static_cast<char>('a' + Rn(26));
            int category = static_cast<int>(Rn(5)), v = static_cast<int>(Rnd());
            uint32_t how = Rn(3);
            printf(" log%u", how);
            if (how == 0) L_write(category, text.c_str());
            else if (how == 1) L_printf(category, "%s#%d", text.c_str(), v);
            else L_printf1("%d:%s", v, text.c_str());
        }
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
