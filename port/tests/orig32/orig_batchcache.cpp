#include "batchtex.h"
#include "bvser.h"
#include "../batchcache_fixture.h"
#include <windows.h>

using namespace batch32;
using bvser32::Word;
struct SolidTexture { U vt; Node links; U width, height, border; Shared<void> sheet; U color; };
struct FileTexture {
    Raw raw;
    U proxy;
    union { char small[16]; char* data; };
    U length, capacity, flag;
    const char* Name() const { return capacity < 16 ? small : data; }
};
static_assert(sizeof(FileTexture) == 0x48);
using File = Shared<FileTexture>;
using Solid = Shared<SolidTexture>;

static Shared<Data>* __cdecl GetData(Shared<Data>* result, const char* name) {
    Byte pixels[256];
    *result = {};
    if (Load(name, pixels)) {
        Shared<Raw> raw{};
        Call(0x44dc10, {0, 16}, {P(&raw), 16, P(pixels)});
        *result = raw.ptr->data;
        ++result->control->strong;
        Call(0x44e880, {P(&raw)});
    }
    return result;
}
static void __cdecl Warning(const char* format, const char* name) {
    char text[128]{};
    std::snprintf(text, sizeof text, format, name);
    Log(1, text);
}
static void Setup() {
    bvser32::Redirect();
    SetImport(0x10c5588, reinterpret_cast<void*>(GetCurrentThreadId));
    HookJump(0x4538c0, reinterpret_cast<void*>(GetData));
    HookJump(0xb7d2b0, reinterpret_cast<void*>(Warning));
    Call(0x1063ec0);
    Call(0x1063f00);
}
static void Teardown() {
    Call(0x1099ce0);
    Check(!Word(0x18ccc94) && !Word(0x18ccca0));
    Call(0x1099ca0);
    Call(0x1099c60);
}
static Solid GetColor(U color) {
    Solid out{};
    Call(0x44d3d0, {}, {P(&out), color});
    return out;
}
static File GetFile(const char* name, U pad) {
    File out{};
    Call(0x44e090, {}, {P(&out), P(name), pad});
    return out;
}
static void Release(File& tex) { Call(0x44e050, {P(&tex)}); tex = {}; }
static void Release(Solid& tex) { Call(0x44d5f0, {P(&tex)}); tex = {}; }
template<class T> static bool Equal(const T& a, const T& b) {
    return a.ptr == b.ptr && a.control == b.control;
}
static void Counts() {
    Check(!Word(0x18ccc7c) && !Word(0x18ccc80));
    std::printf("cache%u/%u/%u ", Word(0x18ccc94), Word(0x18ccca0), (Word(0x1527a2c) - Word(0x1527a28)) / 8);
}
static void Inspect(const Solid& tex) {
    Byte pixels[20]{};
    Call(0x44d320, {0, P(tex.ptr)}, {P(pixels), 20});
    std::printf("solid%u(%u,%u,%u,%u) ", tex.control->strong, tex.ptr->width, tex.ptr->height,
                tex.ptr->border, Call(0x44d3a0, {0, P(tex.ptr)}, {5, 2}) & 255);
    Dump(pixels, sizeof pixels);
}
static void Inspect(const File& tex) {
    if (!tex.ptr) return;
    const auto& raw = tex.ptr->raw;
    std::printf("file%u(%s,%u,%u,%u,%u) ", tex.control->strong, tex.ptr->Name(), raw.width, raw.height, raw.border,
                Call(0x44db30, {0, P(tex.ptr)}, {0, 0}) & 255);
    Dump(raw.data.ptr->first, 16);
}

#include "../batchcache_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 512);
}
