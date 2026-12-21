#pragma once
#include "bvser.h"
#include "statvalues.h"
#include <windows.h>

namespace disk32 {
using bvser32::Word;
using bvser32::Slot;
using stats32::Text;
using U = uint32_t;
constexpr U disk = 0x1936fc8;

static void __cdecl Once() {}
static void __cdecl Log(const char*, ...) {}
static thread_local U tls;
static U __cdecl GetThreadData(U) { return tls; }
static void __cdecl SetThreadData(U key, U cleanup, U owner, U value, U dispose) {
    if (key != disk + 0x5c || owner != Word(key+4)) std::abort();
    if (tls && dispose) Call(Slot(cleanup,1), {0,cleanup}, {tls});
    tls = value;
    --Word(owner+4); // by-value boost::shared_ptr, still held by the disk
}

inline void Setup() {
    bvser32::Redirect();
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0xbbb7f0,reinterpret_cast<void*>(&std::free));
    HookJump(0xefbe80,reinterpret_cast<void*>(&GetThreadData));
    HookJump(0xefcbd0,reinterpret_cast<void*>(&SetThreadData));
    SetImport(0x10c5368,reinterpret_cast<void*>(SetFilePointerEx));
    SetImport(0x10c5558,reinterpret_cast<void*>(CreateFileW));
    SetImport(0x10c5554,reinterpret_cast<void*>(GetFileSize));
    SetImport(0x10c5550,reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c5548,reinterpret_cast<void*>(CreateFileMappingW));
    SetImport(0x10c5544,reinterpret_cast<void*>(MapViewOfFile));
    SetImport(0x10c5540,reinterpret_cast<void*>(UnmapViewOfFile));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    SetImport(0x10c552c,reinterpret_cast<void*>(GetLastError));
    SetImport(0x10c5520,reinterpret_cast<void*>(FormatMessageW));
    SetImport(0x10c54d8,reinterpret_cast<void*>(LocalFree));
    SetImport(0x10c5594,reinterpret_cast<void*>(GetProcessHeap));
    SetImport(0x10c558c,reinterpret_cast<void*>(HeapAlloc));
    SetImport(0x10c5590,reinterpret_cast<void*>(HeapFree));
    Call(0x470f20);
    Call(0x470f20);
    if (Word(0x18ca488)!=disk) std::abort();
}
inline void Finish() {
    Call(0x4710d0);
    if (Word(0x18ca488) || tls) std::abort();
}

struct Mount {
    U value = 0;
    Mount(const char* path, const char* alias = nullptr) {
        Call(0x474f50,{0,0,0,0,P(this)},{P(path),P(alias)});
    }
    Mount(const Mount& other) {
        Call(0x4717b0,{},{P(this),P(&other)});
    }
    Mount& operator=(const Mount& other) {
        Call(0x4717b0,{},{P(this),P(&other)});
        return *this;
    }
    ~Mount() { reset(); }
    void reset() { Call(0x471760,{P(this)}); value=0; }
    bool operator==(const Mount& other) const { return value==other.value; }
    explicit operator bool() const { return value!=0; }
};
struct Buffer {
    char* data;
    U owner;
    char* mBegin;
    char* mEnd;
    explicit Buffer(const char* path, bool copy = false) {
        Call(copy ? 0x475220 : 0x475430,{0,0,0,0,P(this)},{P(path)});
    }
    Buffer(const Buffer&) = delete;
    ~Buffer() { Call(0x434c00,{P(this)}); }
    U Size() const { return mBegin ? U(mEnd-mBegin) : 0; }
};
struct Stream {
    U object = 0;
    explicit Stream(const char* path) { Call(0x475190,{},{P(this),P(path)}); }
    Stream(const Stream&) = delete;
    ~Stream() { if (object) Call(Slot(object,0),{0,object},{1}); }
    unsigned Read(char* out, unsigned size) {
        return Call(Slot(object,3),{0,object},{P(out),size});
    }
};
inline std::string LastError() {
    Text out{};
    Call(0x475470,{0,0,0,0,P(&out)});
    return stats32::Take(out);
}
inline std::string Normalize(const char* path) {
    Text out{};
    Call(0x4713d0,{0,0,0,0,0,P(&out)},{P(path)});
    return stats32::Take(out);
}
} // namespace disk32
