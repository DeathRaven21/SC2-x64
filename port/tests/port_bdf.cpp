#define NOMINMAX
#include <windows.h>
#include "gpg/Bdf.h"
#include "gpg/Platform.h"
using File = gpg::Bdf;
using BaseIO = gpg::BdfIO;

static int64_t ticks;
void PLAT_QueryPerformanceCounter(int64_t* p) { *p = ++ticks; }
void PLAT_QueryPerformanceFrequency(int64_t* p) { *p = 10000000; }

#include "bdf_script.inc"
// Force the high address bits to be significant, including in a copied file.
struct HighMemory : BaseIO {
    Bytes data;
    unsigned pos = 0;
    void* Open(const char*) override { pos = 0; return this; }
    void Close(void*) override {}
    bool Read(void*, void* dest, unsigned n) override {
        if (n > data.size() - pos) return false;
        memcpy(dest,data.data() + pos,n);
        pos += n;
        return true;
    }
    void* AllocSection(unsigned, unsigned n) override {
        return VirtualAlloc(nullptr,n,MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN,PAGE_READWRITE);
    }
    void FreeSection(unsigned, void* ptr) override { VirtualFree(ptr,0,MEM_RELEASE); }
};

static bool NativeChecks() {
    HighMemory mem;
    File f(mem);
    int64_t t;
    unsigned n;
    auto load = [&] { return f.Load("test",t,n); };
    unsigned saved = seed;
    mem.data = Generate(2);
    if (load() != File::Ok || !f.Data(0)) return false;
#if UINTPTR_MAX > UINT32_MAX
    if (uintptr_t(f.Data(0)) <= UINT32_MAX) return false;
#endif
    {
        File copy(f);
        if (copy.Resolve(0,5) != f.Data(0) || f.Resolve(1,5) != f.Data(1)) return false;
    }
    // 0xb7c1d0 dereferences a stale section count after this sequence.
    mem.data = Generate(0);
    if (load() != File::Ok || File(f).Count() != 0) return false;
    mem.data = Generate(1);
    Put(mem.data,32,Get(mem.data,20)-2);
    if (load() != File::InvalidHeader || f.Count()) return false;
    mem.data = Generate(1);
    Put(mem.data,20,Get(mem.data,20)-1);
    if (load() != File::Excess || f.Count()) return false;
    mem.data = Generate(2);
    Put(mem.data,32+6*4,Get(mem.data,20)+1);
    if (load() != File::InvalidHeader || f.Count()) return false;
    seed = saved;
    return true;
}

int main(int argc, char** argv) {
    if (!NativeChecks()) return 9;
    if (argc > 1 && !strcmp(argv[1], "--archives")) return CheckArchives();
    struct Disk : BaseIO {} disk;
    File real(disk);
    int64_t time;
    unsigned n;
    if (real.Load(toc, time, n) != File::Ok || real.Count() != 1) return 3;
    return Run(argc > 1 ? atoi(argv[1]) : 200);
}
