#include "bdf.h"
#include "height_map.h"
#include "vfs.h"
#include "rules_states.h"
#include "../wldboot_fixture.h"

namespace wldboot {
using bvser32::Word;
using bvser32::Slot;
static U device,pool,profile[4],tasks;
static U __cdecl Device() { return P(&device); }
static U __thiscall Resources(void*) { return P(&pool); }
static U* __thiscall Request(void*,U* out,const char* name) {
    Texture(name);
    out[0]=out[1]=0;
    return out;
}
static U __cdecl Profile() { return P(profile); }
static void __fastcall ThreadName(const char*) {}

// Run the two original worker callbacks at Start. This keeps the mapped
// executable and its TLS on the fixture thread, including rule initialization.
extern "C" __attribute__((used)) void __cdecl RunWorldTask(U task) {
    U state=Word(task);
    Verify(!Word(state+0x48));
    auto& label=*reinterpret_cast<stats32::Text*>(state+8);
    Verify(!std::strcmp(label.c_str(),tasks?"Preload Terrain Textures":"Preload Terrain"));
    ++tasks;
    Word(state+0x48)=2;
    Call(0x415240,{},{state});
    Verify(Word(state+0x48)==4);
}
static __attribute__((naked)) void Start() {
    asm volatile("pushl %esi; call _RunWorldTask; addl $4,%esp; ret");
}
static U __cdecl Precision(U flags,U mask) {
    Verify(flags==0x20000 && mask==0x30000);
    return 0;
}
struct Original {
    vfs32::Vfs files{{},"."};
    Input input;
    U previousIO=Word(0x1527ca0);
    explicit Original(const char* dir) {
        files.Add(dir,"/lua",true);
        files.Add(dir,"/lua/common",true);
        files.Add(dir,"/maps",true);
        Word(0x1527ca0)=Word(P(&input));
    }
    ~Original() {
        Word(0x1527ca0)=previousIO;
        std::free(reinterpret_cast<void*>(Word(0x18f0650)));
        Word(0x18f0650)=Word(0x18f0654)=Word(0x18f0658)=0;
    }
    void Run(const char* path,const std::string& mods,U trial) {
        U entry[0x54/4]{},p=P(entry),control=0;
        reftest::Text data;
        data.assign(mods.data(),U(mods.size()));
        Verify(Call(0xa7ec20,{},{p,P(path),P(&data)})==p);
        tasks=0;
        bool loaded=Call(0xa7f820,{0,p},{P(&control)})&255;
        Verify(tasks==2 && !Word(0x18f065c) && !Word(0x18f0648));
        U map=Word(p+0x48),vm=Word(p+0x4c),rules=Word(p+0x50);
        Verify(vm && rules && loaded==bool(map));
        auto& attached=states32::List(rules);
        Verify(attached.first+1==attached.last && attached.first->wrapper==vm);
        Verify(!script32::Run(Word(vm+28),check,"@wldboot"));
        Verify(!script32::Run(Word(vm+28),trial%3==2?"assert(shadow=='mods/')":"assert(not shadow)","@mods"));
        U terrain=map?Word(map+0x34):0,props=map?Word(map+0x3c):0;
        U types=terrain?Word(terrain+4):0;
        Trace(loaded,types?(Word(types+28)-Word(types+24))/20:0,
              props?(Word(props+8)-Word(props+4))/64:0,
              map?(Word(map+0x68)-Word(map+0x64))/8:0);
        if (trial&1) {
            U result[3]{};
            Call(0xa7fe20,{p,0,0,0,P(result)});
            Call(0xa7f110,{},{P(result)});
        }
        Call(0xa7ee90,{},{p});
        if (Word(0x18f0644)) {
            U task=Word(0x18f0644);
            Word(0x18f0644)=0;
            Call(0x414d50,{},{task});
            Call(0xbbc8a0,{},{task});
        }
        Verify(watch32::Empty());
    }
};
static void Prepare() {
    vfs32::Prepare(nullptr);
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    watch32::Install();
    HookJump(0xefdd2e,reinterpret_cast<void*>(runtime32::TypeName));
    for (U f:{0x1066540,0x1066560,0x108d0a0,0x106a3b0,0x106b300,0x106b320,
              0x106b330,0x106b340,0x106b350,0x106b360,0x10671e0,0x106c0c0,0x106c0a0}) Call(f);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    Word(0x18ca4d0)=P(profile);
    static U ops[15]{},methods[14]{};
    device=P(ops); pool=P(methods);
    ops[14]=U(Resources); methods[13]=U(Request);
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x414f20,reinterpret_cast<void*>(Start));
    HookJump(0x518ce0,reinterpret_cast<void*>(Profile));
    HookJump(0xb83ba0,reinterpret_cast<void*>(ThreadName));
    HookJump(0xf03fc8,reinterpret_cast<void*>(Precision));
    HookJump(0x475260,reinterpret_cast<void*>(Preload));
    HookJump(0x475380,reinterpret_cast<void*>(Evict));
}
} // namespace wldboot

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    wldboot::Prepare();
    int result=wldboot::Run<wldboot::Original>(argc,argv);
    disk32::Finish();
    return result;
}
