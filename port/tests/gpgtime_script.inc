// Differential test script for gpg timing (exe 0xb81330 .. 0xb81690). The performance counter and its frequency are
// stand-ins on both sides: the script decides what they return.
#include <cstdio>
#include <cstdint>

static uint32_t g_rng = 0x2c1b3c6du;
static uint32_t Rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static uint32_t Rn(uint32_t n) { return n ? Rnd() % n : 0; }
static int64_t Rnd64(int bits) { uint64_t v = (static_cast<uint64_t>(Rnd()) << 32) | Rnd(); return static_cast<int64_t>(bits >= 64 ? v : v & ((1ull << bits) - 1)); }

static int64_t g_counter = 0, g_frequency = 0;       // what the stand-ins hand out

static int RunScript(int cases) {
    static const int64_t kFreq[] = {10000000, 3579545, 2533205, 14318180, 1000, 2994369000ll, 1};
    for (int id = 0; id < cases; id++) {
        g_frequency = Rn(4) ? kFreq[Rn(7)] : 1 + Rnd64(static_cast<int>(1 + Rn(40)));
        T_reset();
        printf("case %d freq %lld", id, static_cast<long long>(g_frequency));
        for (int k = 0; k < 6; k++) {
            // counter readings: mostly rising, sometimes going back (the original then hands out last + 1)
            if (Rn(5) == 0) g_counter -= Rnd64(static_cast<int>(Rn(34)));
            else g_counter += Rnd64(static_cast<int>(Rn(36)));
            if (Rn(40) == 0) g_counter = Rnd64(62);
            printf(" t=%lld", static_cast<long long>(T_ticks()));
        }
        int64_t t = Rnd64(static_cast<int>(1 + Rn(46)));
        printf(" ms(%lld)=%.17g us=%lld", static_cast<long long>(t), T_toMs(t), static_cast<long long>(T_toUs(t)));
        float f = static_cast<float>(Rnd() & 0xffffff) / static_cast<float>(1u << (Rn(20)));
        printf(" f=%.9g sec=%lld msec=%lld", static_cast<double>(f), static_cast<long long>(T_secToTicks(f)), static_cast<long long>(T_msToTicks(f)));
        int64_t us = Rnd64(static_cast<int>(1 + Rn(44)));
        printf(" us2t(%lld)=%lld", static_cast<long long>(us), static_cast<long long>(T_usToTicks(us)));
        g_counter += 1000; T_timerReset(); g_counter += Rnd64(30);
        printf(" elapsed=%lld", static_cast<long long>(T_timerElapsed()));
        g_counter += Rnd64(20);
        printf(" since=%lld start=%lld\n", static_cast<long long>(T_sinceLast()), static_cast<long long>(T_start()));
    }
    printf("done %d cases\n", cases);
    return 0;
}
