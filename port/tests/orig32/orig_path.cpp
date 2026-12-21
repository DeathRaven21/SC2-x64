#include "orig32.h"
#include "../path_env.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using U = uint32_t;
struct MsvcString { U proxy; union { char small[16]; char* heap; }; U size, cap; };
static_assert(sizeof(MsvcString) == 28);
static std::string Take(MsvcString& value) {
    std::string out(value.cap < 16 ? value.small : value.heap, value.size);
    Call(0x4034a0, {0, P(&value)});
    return out;
}

static char* __cdecl HostCwd(char* dest, int size) {
    std::snprintf(dest, size, "%s", TestCwd().c_str());
    return dest;
}
static char* __cdecl HostDriveCwd(int drive, char* dest, int size) {
    std::snprintf(dest, size, "%s", TestDriveCwd(drive).c_str());
    return dest;
}
static int __cdecl HostJoin(char* out, const char* fmt, const char* a, const char* b) {
    // The original uses the same array for the first %s and the output.
    const std::string first(a);
    if (std::strcmp(fmt, "%s/%s") != 0) std::abort();
    return std::snprintf(out, 260, fmt, first.c_str(), b);
}
static int __cdecl HostFormat(char* out, size_t n, const char* fmt, va_list args) {
    return _vsnprintf(out, n, fmt, args);
}

static void Inspect(const char*, const char*, const char*, const char*, int);
#include "../path_script.inc"

static void Inspect(const char* path, const char* base, const char* ext, const char* mask, int error) {
    const U s = P(path);
    const U suffix = Call(0x412ad0, {}, {s});
    const bool matches = path && mask && (Call(0x4133d0, {}, {s, P(mask)}) & 0xff);
    std::printf("%d %d %d %d %d %d %d %d ", path && (Call(0x412420, {}, {s}) & 0xff),
                static_cast<int>(Call(0x4124c0, {}, {s})), int(Call(0x412500, {}, {s}) & 0xff),
                int(Call(0x412560, {}, {s}) & 0xff), int(Call(0x4125e0, {}, {s}) & 0xff),
                suffix ? int(suffix - s) : -1, matches, int(Call(0x413300, {}, {s, P(mask)}) & 0xff));
    MsvcString value{};
    const U dest = P(&value);
    auto emit = [&](U result) {
        if (result != dest) std::abort();
        Text(Take(value));
    };
    emit(Call(0x412620, {}, {dest, s, P(base)}));
    emit(Call(0x412b10, {}, {dest, s, P(ext)}));
    emit(Call(0x412c40, {}, {dest, s, P(ext)}));
    for (U flag : {0u, 1u}) {
        emit(Call(0x412d70, {}, {dest, s, flag}));
        emit(Call(0x413210, {0, 0, 0, 0, dest}, {s, flag}));
    }
    emit(Call(0x412f90, {0, 0, 0, 0, 0, dest}, {s}));
    bool resolved = false;
    emit(Call(0x413470, {}, {dest, s, P(&resolved)}));
    std::printf("%d ", resolved);
    emit(Call(0x413470, {}, {dest, s, 0}));
    emit(Call(0x413910, {static_cast<U>(error), 0, 0, 0, dest}));
}

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    HookJump(0xefee70, reinterpret_cast<void*>(&TestDrive));
    HookJump(0xefec2b, reinterpret_cast<void*>(&HostCwd));
    HookJump(0xefec74, reinterpret_cast<void*>(&HostDriveCwd));
    HookJump(0xefecbe, reinterpret_cast<void*>(&HostJoin));
    HookJump(0xf21edc, reinterpret_cast<void*>(&HostFormat));
    return Run(argc > 1 ? std::atoi(argv[1]) : 16384);
}
