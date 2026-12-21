// Differential test script for gpg::Stream (base) and gpg::MemBufferStream (exe 0xb81f30 .. 0xb823e0, 0xb831d0 ..).
// The including file provides the M_ adapters working on an opaque stream pointer:
//   M_new1(capacity)  M_new2(bufferSize, length, fill seed)  M_new3(size, fill seed)  M_newBase()  M_delete(s)
//   M_tell M_seek M_read M_readNB M_unget M_atEnd M_write M_flush M_close  (the ten virtual slots)
//   M_state(s, v): v[0..4] = read position, read end, write position, write end (offsets from their starts),
//   capacity of the output buffer; returns a hash of the readable bytes [read start, read end).
// Kept away from, because the original does not survive them: capacity 0 (the grow loop never ends), seeking a
// read-only stream past its end or in write mode (writes through a null pointer), negative positions, and reads
// that would run past the buffer (after a seek beyond the end the read position can be behind the read end, and
// the original then copies whatever memory follows).
#include <cstdio>
#include <cstdint>
#include <cstring>

static uint32_t g_rng = 0x7f4a7c15u;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }
static void Fill(char* p, unsigned n, uint32_t seed) { for (unsigned i = 0; i < n; i++) { seed = seed * 1664525u + 1013904223u; p[i] = static_cast<char>(seed >> 24); } }
static uint32_t Fnv(const char* p, unsigned n) { uint32_t h = 2166136261u; for (unsigned i = 0; i < n; i++) h = (h ^ static_cast<unsigned char>(p[i])) * 16777619u; return h; }

static void State(MStream* s) {
    int v[5]; uint32_t h = M_state(s, v);
    printf(" [r%d/%d w%d/%d cap%d %08x]", v[0], v[1], v[2], v[3], v[4], h);
}

static int RunScript(int cases) {
    for (int id = 0; id < cases; id++) {
        uint32_t kind = 1 + Rn(3);
        if (Rn(50) == 0) kind = 0;
        MStream* s;
        printf("case %d kind %u", id, kind);
        if (kind == 0) s = M_newBase();
        else if (kind == 1) s = M_new1(1 + Rn(Rn(3) ? 16u : 600u));
        else if (kind == 2) { unsigned size = 1 + Rn(200); s = M_new2(size, Rn(size + 1), Rnd()); }
        else s = M_new3(Rn(200), Rnd());
        if (kind != 0) State(s);
        uint32_t steps = 3 + Rn(30);
        for (uint32_t k = 0; k < steps; k++) {
            int v[5] = {0, 0, 0, 0, 0};
            if (kind != 0) M_state(s, v);
            int size = v[1] > v[2] ? v[1] : v[2];              // what a seek will take as the end
            switch (Rn(kind == 0 ? 9u : 12u)) {
            case 0: case 9: case 10: {                          // write
                char buf[64]; unsigned n = Rn(Rn(4) ? 20u : 64u); Fill(buf, n, Rnd());
                printf(" W%u=%d", n, M_write(s, buf, n)); break; }
            case 1: case 11: {                                  // read
                char buf[64]; memset(buf, 0x55, sizeof buf); unsigned n = Rn(64);
                if (v[0] > v[1] && v[0] + static_cast<int>(n) > v[4]) n = 0;      // would copy bytes from outside the buffer
                unsigned got = M_read(s, buf, n); printf(" R%u=%u:%08x", n, got, Fnv(buf, sizeof buf)); break; }
            case 2: {
                char buf[64]; memset(buf, 0x55, sizeof buf); unsigned n = Rn(64);
                if (v[0] > v[1] && v[0] + static_cast<int>(n) > v[4]) n = 0;
                unsigned got = M_readNB(s, buf, n); printf(" N%u=%u:%08x", n, got, Fnv(buf, sizeof buf)); break; }
            case 3: { int mode = static_cast<int>(Rn(4)); printf(" T%d=%lld", mode, static_cast<long long>(M_tell(s, mode))); break; }
            case 4: printf(" E=%d", M_atEnd(s)); break;
            case 5: printf(" F=%d", M_flush(s)); break;
            case 6: M_unget(s, static_cast<int>(Rn(256))); printf(" U"); break;
            case 7: { int mode = static_cast<int>(Rn(4)); printf(" C%d=%d", mode, M_close(s, mode)); break; }
            default: {                                          // seek
                int mode = kind == 3 ? 1 : static_cast<int>(Rn(4)), origin = static_cast<int>(Rn(Rn(8) ? 3u : 5u));
                int64_t off;
                int lowest = 0;                                 // the lowest position among those the mode moves
                if (origin == 1) { lowest = 1 << 30; if (mode & 1) lowest = v[0]; if ((mode & 2) && v[2] < lowest) lowest = v[2]; if (mode == 0) lowest = 0; }
                int room = kind == 3 ? size : size + static_cast<int>(Rn(Rn(4) ? 40u : 3000u));
                if (origin == 0) off = static_cast<int64_t>(Rn(static_cast<uint32_t>(room) + 1));
                else if (origin == 1) { int hi = kind == 3 ? size - v[0] : 60; off = static_cast<int64_t>(Rn(static_cast<uint32_t>(lowest + hi) + 1)) - lowest; }
                else if (origin == 2) off = kind == 3 ? -static_cast<int64_t>(Rn(static_cast<uint32_t>(size) + 1)) : static_cast<int64_t>(Rn(static_cast<uint32_t>(size) + 50)) - size;
                else off = static_cast<int64_t>(Rn(100));       // an origin the function does not know: positions stay
                printf(" S%d,%d,%lld=%lld", mode, origin, static_cast<long long>(off), static_cast<long long>(M_seek(s, mode, origin, off)));
                break; }
            }
            if (kind != 0) State(s);
        }
        M_delete(s);
        printf("\n");
    }
    printf("done %d cases\n", cases);
    return 0;
}
