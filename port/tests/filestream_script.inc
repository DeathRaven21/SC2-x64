// Differential test script for gpg::FileStream (exe 0xb81790 .. 0xb81f20). Both sides work on real files in the
// current directory (the original through the real kernel32 functions put into its import slots).
// The including file provides kFile (this side's file name) and the F_ adapters:
//   F_open(name, mode, options) F_delete(s)  F_tell F_seek F_read F_atEnd F_write F_flush F_close
//   F_state(s, v): v[0] = open modes, v[1..4] = read position, read end, write position, write end (offsets).
// Read buffers are twice the requested size and hashed whole (see the note in FileStream::VirtRead).
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

static uint32_t g_rng = 0x3c6ef372u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }
static uint32_t Fnv(const char* p, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; i < n; i++) h = (h ^ static_cast<unsigned char>(p[i])) * 16777619u; return h; }

static void State(FStream* s) { int v[5]; F_state(s, v); printf("[m%d r%d/%d w%d/%d]", v[0], v[1], v[2], v[3], v[4]); }
static void FileSummary() {
    FILE* f = fopen(kFile, "rb");
    if (!f) { printf(" file=none"); return; }
    std::vector<char> all; char buf[4096]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) all.insert(all.end(), buf, buf + n);
    fclose(f);
    printf(" file=%u:%08x", static_cast<unsigned>(all.size()), Fnv(all.data(), all.size()));
}
static unsigned Size() { static const unsigned k[] = {0, 1, 7, 100, 1000, 4095, 4096, 4097, 5000, 9000}; return Rn(3) ? Rn(300) : k[Rn(10)] + Rn(3); }

static int RunScript(int cases) {
    std::vector<char> data(20000), back(40100);
    for (int id = 0; id < cases; id++) {
        // options: 0 create always, 2 open always, 3 open existing, 4 truncate existing; sometimes a missing file
        static const unsigned kOpt[] = {0, 0, 2, 3, 3, 3, 4, 1};
        unsigned options = id == 0 ? 0 : kOpt[Rn(8)];
        int mode = id == 0 ? 3 : static_cast<int>(1 + Rn(3));
        if (Rn(25) == 0) { remove(kFile); printf("case %d removed", id); } else printf("case %d", id);
        FStream* s = F_open(kFile, mode, options);
        printf(" open(%d,%u)", mode, options); State(s);
        uint32_t steps = 2 + Rn(25);
        for (uint32_t k = 0; k < steps; k++) {
            switch (Rn(12)) {
            case 0: case 1: case 2: case 3: {
                unsigned n = Size(); for (unsigned i = 0; i < n; i++) data[i] = static_cast<char>(Rnd());
                printf(" W%u=%d", n, F_write(s, data.data(), n)); break; }
            case 4: case 5: case 6: {
                unsigned n = Size(); memset(back.data(), 0x55, 2 * n + 64);
                unsigned got = F_read(s, back.data(), n); printf(" R%u=%u:%08x", n, got, Fnv(back.data(), 2 * n + 64)); break; }
            case 7: { int m = static_cast<int>(Rn(4)); printf(" T%d=%lld", m, static_cast<long long>(F_tell(s, m))); break; }
            case 8: printf(" E=%d", F_atEnd(s)); break;
            case 9: printf(" F=%d", F_flush(s)); break;
            case 10: if (Rn(4) == 0) { int m = static_cast<int>(Rn(4)); printf(" C%d=%d", m, F_close(s, m)); } break;
            default: {
                int m = static_cast<int>(Rn(4)), origin = static_cast<int>(Rn(Rn(10) ? 3u : 4u));
                long long off = origin == 0 ? static_cast<long long>(Rn(Rn(3) ? 6000u : 30000u)) : static_cast<long long>(Rn(3000)) - (Rn(3) ? 2500 : 200);
                printf(" S%d,%d,%lld=%lld", m, origin, off, static_cast<long long>(F_seek(s, m, origin, off))); break; }
            }
            State(s);
        }
        F_delete(s);
        FileSummary();
        printf("\n");
    }
    remove(kFile);
    printf("done %d cases\n", cases);
    return 0;
}
