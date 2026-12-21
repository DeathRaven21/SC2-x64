#include "../deviced3d9_fixture.h"
#include "display_fixture.h"
#include "classic_locale.h"
#include "queues9.h"
using namespace display32;

// 0xba9660 constructs only the array vptrs. Give the x86 state manager
// a deterministic nonmatching cache before the first Defaults() on each
// allocation, so the comparison does not depend on recycled heap data.
static void* __cdecl Allocate(size_t bytes) {
    void* p=std::malloc(bytes ? bytes : 1);
    if (bytes==0xc87c) std::memset(p,0xcd,bytes);
    return p;
}
static LONG WINAPI Increment(LONG* value) { return InterlockedIncrement(value); }
static LONG WINAPI Decrement(LONG* value) { return InterlockedDecrement(value); }
static void Init(Context32& c,const DeviceContext& input) {
    c.Init(input.api);
    c.option08=input.option08; c.adapter=input.adapter; c.vsync=input.vsync;
    c.heads.Allocate(input.HeadCount());
    for (U i=0;i<c.heads.size();++i) {
        auto& h=c.heads.first[i];
        h.Init(input.heads[i]); h.Extra(input.heads[i]);
    }
}
struct Ref { U ptr; U* control; };
// Use a separate buffer to exercise both in-place branches of the generic
// insertion helper on references from the renderer's format cache.
static void FormatCopies(U* dev) {
    List<Ref> v{};
    Call(0xb9ff50,{P(&v)});
    for (U i=0;i<4;++i) {
        Ref entry{};
        Call(0xb9c6f0,{0,P(dev)},{P(&entry),i});
        Call(0xba0090,{0,P(&entry)},{P(&v)});
        Call(0xb9f240,{P(&entry)});
    }
    Call(0xb9ffa0,{0,P(&v)});
    Call(0xba1900,{0,P(v.first+2)},{P(&v),P(v.first+1)});
    Call(0xba1900,{0,P(v.first+1)},{P(&v),P(v.last)});
    Check(v.size()==6);
    for (const auto& f : v) {
        Word(*reinterpret_cast<U*>(f.ptr+4));
        Word(f.control[1]);
    }
    Call(0xba0690,{0,P(v.last)},{P(v.first)});
    std::free(v.first);
}
#include "renderer_calls.h"

static void Inspect(U* dev) {
    Regs self{0,P(dev)};
    Word(Call(0xb9bc60,self));
    DumpContext(*reinterpret_cast<Context32*>(Call(0xb9bc50,self)));
    for (const auto& s : *reinterpret_cast<List<String>*>(Call(0xb9bc40,self))) std::puts(s.c_str());
    List<DisplayMode> modes{};
    Call(0xb9bc80,self,{P(&modes),primary});
    for (const auto& mode : modes) floats::Print(mode);
    std::free(modes.first);
    Ref pipeline{};
    Check(Call(0xb9bd60,self,{P(&pipeline)})==P(&pipeline));
    Word(pipeline.control ? pipeline.control[1] : 0);
    Check(bool(pipeline.ptr)==bool(dev[0x9c/4]));
    if (!pipeline.ptr) return;
    CheckRendererCalls(dev,false,heads-1);
    FormatCopies(dev);
    Check(dev[0x9c/4]==P(&device));
    Word(Call(0xb9d1a0,self));
    for (U i=0;i<heads;++i) Call(0xb9d3f0,self,{Call(0xb9bd20,self,{i})});
    Ref f{};
    Call(0xb9c6f0,self,{P(&f),seed%19});
    Check(Call(0xb9d660,self,{f.ptr,P(f.control)})&255);
    if (scenario!=10) {
        Call(0xb9d210,self);
        Call(0xb9d240,self);
        Call(0xb9d280,self,{0});
    }
    Call(0xb9b520,{P(&pipeline)});
}

static void Apply(const DeviceContext& initial,const DeviceContext& replacement) {
    Context32 a{},b{};
    Init(a,initial); Init(b,replacement);
    U dev[0xe4/4]{};
    queues9::Thread(Thread());
    queues9::At(0x18f3238)=P(dev);
    Regs self{0,P(dev)};
    Check(Call(0xb9b410,{},{P(dev)})==P(dev));
    Inspect(dev);
    Call(0xb9b690,self,{P(&a)});
    Inspect(dev);
    U& parameters=dev[0xd8/4];
    if (dev[0x9c/4]) {
        Ref old{};
        Call(0xb9bd60,self,{P(&old)});
        heads=replacement.HeadCount();
        // The original overwrites its old array pointer. Reclaim the orphan.
        U previous=parameters;
        Call(0xb9cfc0,self,{P(&b)});
        std::free(reinterpret_cast<void*>(previous));
        Check(old.ptr!=dev[0x90/4] && old.control[1]==1);
        Call(0xb9b520,{P(&old)});
        Inspect(dev);
        previous=parameters;
        Call(0xb9d190,self);
        std::free(reinterpret_cast<void*>(previous));
        Inspect(dev);
        if (seed&0x80) {
            heads=initial.HeadCount();
            Call(0xb9b690,self,{P(&a)});
            Inspect(dev);
        }
        if (seed&0x40) {
            Call(0xb9b9d0,self);
            Inspect(dev);
        }
    }
    // Shutdown deletes this array without clearing the field. Prevent the
    // destructor from freeing it twice after failure or explicit Shutdown.
    if (!dev[0x9c/4]) parameters=0;
    Check(Call(0xb9b500,self,{0})==P(dev));
    queues9::At(0x18f3238)=P(queues9::dev);
    b.Destroy(); a.Destroy();
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xefe00e,reinterpret_cast<void*>(Allocate));
    ClassicLocale32 locale;
    queues9::Init(&device);
    SetImport(0x10c5470,reinterpret_cast<void*>(Increment));
    SetImport(0x10c546c,reinterpret_cast<void*>(Decrement));
    SetImport(0x10c5a08,reinterpret_cast<void*>(Open9));
    SetImport(0x10c5a90,reinterpret_cast<void*>(VertexName));
    SetImport(0x10c5a8c,reinterpret_cast<void*>(PixelName));
    const U texts[]{0x13a6f48,0x13a6f14,0x13a6ed4,0x13a6e90,0x13a6e68,
                    0x13a6e34,0x13a6df0,0x13a6db8,0x13a6d78,0x13a6d54};
    auto* diagnostics=reinterpret_cast<String*>(0x152b6c0);
    for (U i=0;i<10;++i) diagnostics[i].Set(reinterpret_cast<const char*>(texts[i]));
    int result=ExerciseDevice9(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
    queues9::Finish();
    Call(0x10bfaa0);
    Call(0x10bfac0);
    for (U i=0;i<10;++i) Call(0x4034a0,{0,P(diagnostics+i)});
    return result;
}
