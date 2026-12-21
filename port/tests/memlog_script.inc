// Differential test script for the log indentation and Moho::MemLogScope (exe 0x406120 .. 0x406340).
// The scope's destructor calls two things the pass has not reached (the once-created log
// buffer, the log write). Both sides use the same stand-ins: a fixed non-null buffer,
// and LogLine() which prints the line into the transcript.
// The including file provides M_init, M_push, M_pop, M_new, M_setStat, M_delete and the views M_depth, M_width,
// M_indent (length and FNV hash of the indent string).
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

static uint32_t g_rng = 0x6d2b79f5u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

// stand-in for the log write
static void LogLine(int category, const char* text) { printf("  log %d [%s]\n", category, text); }

static void State(const char* tag) {
    unsigned len = 0, hash = 0;
    M_indent(&len, &hash);
    printf("%s depth=%d width=%d indent=%u/%08x\n", tag, M_depth(), M_width(), len, hash);
}

static int RunScript(int cases) {
    static const char* const kFormats[] = {"MEM: %i bytes OGRID", "MEM: %i bytes PATH MANAGER", "MEM: %i bytes AGENT MANAGER",
                                           "MEM: %i bytes Build gpnav Static Cost Fields", "%i", "no number here", "short %i"};
    for (int id = 0; id < cases; id++) {
        M_init();
        printf("case %d\n", id);
        State("init");
        std::vector<Scope*> open;
        int extra = 0;                              // direct pushes not yet popped
        uint32_t steps = 5 + Rn(40);
        for (uint32_t s = 0; s < steps; s++) {
            switch (Rn(5)) {
            case 0: case 1: {
                const char* f = kFormats[Rn(7)];
                Scope* sc = M_new(f);
                if (Rn(2)) { int v = static_cast<int>(Rnd()); M_setStat(sc, v); printf("stat %d ", v); }
                open.push_back(sc);
                State("scope+");
                break; }
            case 2:
                if (!open.empty()) { M_delete(open.back()); open.pop_back(); State("scope-"); }
                break;
            case 3: M_push(); extra++; State("push"); break;
            default:
                if (extra > 0) { M_pop(); extra--; State("pop"); }
                break;
            }
        }
        while (!open.empty()) { M_delete(open.back()); open.pop_back(); }
        while (extra > 0) { M_pop(); extra--; }
        State("end");
    }
    printf("done %d cases\n", cases);
    return 0;
}
