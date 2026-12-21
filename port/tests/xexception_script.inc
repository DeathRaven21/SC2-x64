// Differential test script for Moho::XException, compiled against the 64-bit port and against the original code.
// XException calls two platform functions that are not ported yet (capture / format a call stack). Both sides get
// the same stand-ins for them: FakeCapture() and FakeFormat() below. On the original side the two functions in the
// exe are redirected to them (see orig_xexception.cpp), on the port side they are linked in as the PLAT_ functions.
// The including file provides X_new1, X_new2, X_what, X_count, X_frame and X_delete.
#include <cstdio>
#include <cstdint>
#include <string>

static uint32_t g_rng = 0x1f123bb5u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }

static unsigned g_fakeDepth = 0;        // how many frames the next capture finds
static uint32_t g_fakeBase = 0;

// stand-in for the stack capture: frame i is the address g_fakeBase + 16 * i
static unsigned FakeCapture(unsigned maxFrames, uint32_t* out32, void** out) {
    unsigned n = g_fakeDepth < maxFrames ? g_fakeDepth : maxFrames;
    for (unsigned i = 0; i < n; i++) {
        uint32_t a = g_fakeBase + 16u * i;
        if (out32) out32[i] = a; else out[i] = reinterpret_cast<void*>(static_cast<uintptr_t>(a));
    }
    return n;
}
// stand-in for the formatter: one line per frame
static std::string FakeFormat(int count, const uint32_t* f32, void* const* f) {
    std::string s;
    char line[48];
    for (int i = 0; i < count; i++) {
        uint32_t a = f32 ? f32[i] : static_cast<uint32_t>(reinterpret_cast<uintptr_t>(f[i]));
        snprintf(line, sizeof line, "  #%d 0x%08X\n", i, a);
        s += line;
    }
    return s;
}

static void Show(const char* tag, Obj* x) {
    const char* w1 = X_what(x);
    std::string first = w1;
    const char* w2 = X_what(x);                    // second call must return the kept text
    printf("%s count=%d same=%d len=%u [%s]\n", tag, X_count(x), (int)(first == w2), (unsigned)first.size(), first.c_str());
    int n = X_count(x);
    if (n > 0) printf("  frames %08x .. %08x\n", X_frame(x, 0), X_frame(x, n - 1));
}

static int RunScript(int cases) {
    static const char* const kWords[] = {"", "x", "Bad unit id", "exactly15chars!", "sixteen chars!!!", "Attempt to index a nil value in a much longer message that needs the heap",
                                         "line one\nline two", "100% {braces} \"quotes\""};
    for (int id = 0; id < cases; id++) {
        std::string msg = kWords[Rn(8)];
        if (Rn(3) == 0) { unsigned extra = Rn(300); for (unsigned i = 0; i < extra; i++) msg += static_cast<char>('a' + Rn(26)); }
        // thrown here: the constructor captures the stack itself
        static const unsigned kDepth[] = {0, 1, 2, 7, 31, 32, 33, 50};
        g_fakeDepth = kDepth[Rn(8)]; g_fakeBase = 0x00400000u + (Rnd() & 0x00fffff0u);
        printf("case %d depth %u\n", id, g_fakeDepth);
        Obj* a = X_new1(msg.c_str());
        Show("thrown", a);
        X_delete(a);
        // re-thrown with a stack captured elsewhere
        uint32_t frames[32];
        int count = static_cast<int>(Rn(4) == 0 ? 0 : Rn(4) == 0 ? 32 : Rn(33));
        for (int i = 0; i < 32; i++) frames[i] = Rnd();
        Obj* b = X_new2(msg.c_str(), frames, count);
        Show("given", b);
        X_delete(b);
    }
    printf("done %d cases\n", cases);
    return 0;
}
