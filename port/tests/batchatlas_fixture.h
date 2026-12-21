#pragma once
#include "batchtex_fixture.h"
#include <algorithm>

using namespace batchtest;
static U live = 0, serial = 0, locks = 0;
struct Backing {
    U id, pitch;
    Bytes bytes;
    Backing(U width, U height, U format, bool alternate)
        : id(++serial), pitch((width + 3) / 4 * 16 + (id % 2 ? 0 : 32)),
          bytes(pitch * ((height + 3) / 4), 0x5e) {
        std::printf("make%u(%u,%u,%u,%d) ", id, width, height, format, int(alternate));
        ++live;
    }
    ~Backing() { --live; }
    bool Lock(U& stride, void*& data) {
        const bool ok = ++locks % 11 != 0;
        std::printf("lock%u/%u/%d ", id, pitch, int(ok));
        stride = pitch;
        data = bytes.data();
        return ok;
    }
    void Unlock() {
        uint64_t hash = 14695981039346656037ull;
        for (auto b : bytes) hash = (hash ^ b) * 1099511628211ull;
        std::printf("unlock%u ", id);
        floats::Print(hash);
        Dump(bytes.data(), (std::min)(std::size_t(16), bytes.size()));
    }
};
static Bytes Blocks(U width, U height, U seed) {
    Bytes bytes(((width + 3) / 4) * ((height + 3) / 4) * 16);
    floats::Random rng{seed};
    for (auto& b : bytes) b = Byte(rng.Next());
    return bytes;
}
