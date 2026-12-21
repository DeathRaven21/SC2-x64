#include "effect_layout.h"
#include "../effectfactory_fixture.h"
using namespace factory;

namespace factory {
static const effect32::Context* current;
static U Owners() { return current->bytes.Owners(); }
static U& At(U p) { return *reinterpret_cast<U*>(p); }
static void __thiscall DeviceCheck(void*) { Mark('D'); }
static U dev9[0xe4/4]{}, dev10[0x13c/4]{};

// Use the original ostream::write and its short-write branch. Supply only
// a filebuf sink and the MSVC runtime operations that surround it.
static U* iosBase;
static U __thiscall Put(void*,const char* data,U n) { return Write(data,n); }
static U* __stdcall Open(U* stream,const char* filename,U mode) {
    static U vb[]{0,0x54};
    static U sinkSlots[13]{};
    sinkSlots[8]=P((void*)Put);
    static U sink=P(sinkSlots);
    Check(mode==0x20);
    Opened(filename);
    std::memset(stream,0,0x88);
    iosBase=stream+0x54/4;
    stream[0]=P(vb);
    stream[0x50/4]=opened ? 1 : 0;
    stream[(0x54+0x28)/4]=P(&sink);
    return stream;
}
static int __cdecl Close(U file) {
    Check(file==1 && opened);
    Mark((iosBase[2]&4) ? '!' : 'X');
    return 0;
}
static void __thiscall Destroy(U* ios) { Check(ios==iosBase); }
static void __cdecl DestroyBase(void*) {}
static void __thiscall Mutex(void*) {}
static int __cdecl Unwinding() { return 0; }

// The two x86 factories allocate sentinel-terminated macro arrays using
// operator new[] and leave them allocated. Reclaim each after its call.
static void* macroArray;
static void* __cdecl NewMacros(size_t n) {
    Check(!macroArray && n && n<=48*sizeof(D3DXMACRO));
    macroArray=std::malloc(n);
    return macroArray;
}
static void DropMacros(U size) {
    Check(bool(macroArray)==bool(size));
    std::free(macroArray);
    macroArray=nullptr;
}
static void Init() {
    static U slots[5]{};
    slots[4]=P((void*)DeviceCheck);
    static U state[]{0,P(&manager)};
    dev9[0]=P(slots);
    dev9[0x90/4]=P(state);
    dev9[0x9c/4]=P(&device9);
    dev10[0]=0x13a79b4;
    dev10[0x4c/4]=P((void*)Create10);
    dev10[0xd4/4]=P(&device10);
    SetImport(0x10c5a2c,(void*)Parse);
    SetImport(0x10c5a58,(void*)Create9);
    HookJump(0xefa0e2,(void*)NewMacros);
    HookJump(0x5240b0,(void*)Open);
    HookJump(0xf00d0b,(void*)Close);
    HookJump(0x524170,(void*)Destroy);
    HookJump(0xefa491,(void*)DestroyBase);
    HookJump(0xefa348,(void*)Mutex);
    HookJump(0xefa351,(void*)Mutex);
    HookJump(0xefaba0,(void*)Unwinding);
}

static void Test(const effectctx::Sample& s) {
    U nativePool[11]{};
    Call(0xba4e30,{},{P(nativePool),P("pool"),P(&pool)});
    effect32::Buffer data{};
    if (length) {
        Call(0xb5aa70,{0,length+4},{P(&data)});
        std::memcpy(const_cast<char*>(data.first)+2,input,length);
        data.first+=2;
        data.last-=2;
    }
    effect32::Context base{}, c{};
    base.Init();
    Call(0xb97f50,{},{P(&c),s.flag,P(s.name),P(s.path),P(&data),P(&base.macros),usePool?P(nativePool):0});
    Call(0xb98180,{P(&data)});
    c.source=source;
    for (U i=0;i<s.count;++i) c.Add(i ? s.defs[i].key : "VERSION",s.defs[i].value);
    current=&c;
    U out[2]{};
    Check(Call(0xb9bda0,{0,P(dev9)},{P(out),P(&c)})==P(out));
    DropMacros(s.count);
    Mark(out[0]?'Y':'N');
    if (out[0]) {
        Check(At(out[0]+0x74)==P(&effect9) && At(out[0]+4)==out[0] && At(out[0]+8)==out[1]);
        reinterpret_cast<effect32::Context*>(out[0]+12)->Dump();
        Call(0xb98180,{P(out)});
    } else Check(!out[1]);
    out[0]=out[1]=0;
    Check(Call(0xbb0620,{0,P(dev10)},{P(out),P(&c)})==P(out));
    DropMacros(s.count+20);
    Check(out[0] && out[1]);
    Mark(At(out[0]+0x6c)?'Y':'N');
    reinterpret_cast<effect32::Context*>(out[0]+4)->Dump();
    Call(0xb98180,{P(out)});
    c.Dump();
    current=nullptr;
    c.Drop();
    base.Drop();
    Call(0xba4ed0,{0,P(nativePool)},{0});
}
} // namespace factory
#include "../effectfactory_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    factory::Init();
    return Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
