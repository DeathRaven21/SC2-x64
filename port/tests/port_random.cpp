#include "gpg/Random.h"
#include "float_fixture.h"
#include <initializer_list>
#include <thread>

static uint32_t ticks = 0x12345678;
uint32_t PLAT_GetTickCount() { return ticks; }
static gpg::Random& Generator(bool tls) {
    static gpg::Random instance;
    return tls ? gpg::Random::Thread() : instance;
}
static void Seed(uint32_t seed) { Generator(false).Seed(seed); }
static void Reseed() { Generator(false).SeedFromClock(); }
static void Unseeded() { Generator(false).remaining = -1; }
static void Snapshot(bool tls) {
    auto& rng = Generator(tls);
    floats::Print(rng.words);
    floats::Print(rng.cursor);
    floats::Print(rng.remaining);
    putchar('\n');
}
static uint32_t Draw(bool tls, int) { return Generator(tls).Next(); }
static uint32_t Bit(bool tls) { return Generator(tls).Bit(); }
static uint32_t Integer(bool tls, bool one, uint32_t lo, uint32_t hi, int) {
    auto& rng = Generator(tls);
    return one ? rng.Integer(hi) : rng.Integer(lo,hi);
}
static double Real(bool tls, int op, float a, float b) {
    auto& rng = Generator(tls);
    switch (op) {
    case 0: return rng.Unit();
    case 1: return rng.UnitInclusive();
    case 2: return rng.Uniform(a);
    default: return rng.Uniform(a,b);
    }
}
static uint32_t Lcg(uint32_t& x) { return gpg::AdvanceLcg(x); }
#include "random_script.inc"
int main(int argc, char** argv) {
    int result = Run(argc > 1 ? atoi(argv[1]) : 50000);
    // Native-only checks for independent TLS and copying between refreshes.
    auto copy = Generator(true);
    bool ok = true;
    std::thread worker([&] {
        gpg::Random reference(ticks);
        for (unsigned i = 0; i < 2048; ++i)
            if (reference.Next() != gpg::Random::Thread().Next()) ok = false;
    });
    worker.join();
    for (unsigned i = 0; i < 2048; ++i)
        if (copy.Next() != Generator(true).Next()) ok = false;
    if (copy.Integer(0xffffffffu) != Generator(true).Next()) ok = false;
    return ok ? result : 1;
}
