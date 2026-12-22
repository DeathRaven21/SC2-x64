#include "rules_runtime.h"
#include "entity_category.h"
#include "../rulepreload_fixture.h"

namespace rulepreload {
using bvser32::Word;

// Keep the mapped executable and its TLS on the test thread. Both scheduling
// paths invoke the stored callback through 0x415430, then publish completion.
extern "C" __attribute__((used)) void __cdecl RunRuleWorker(U task) {
    U state=Word(task);
    if (Word(state+0x48)==4) return;
    Require(!Word(state+0x48));
    auto label=reinterpret_cast<stats32::Text*>(state+8)->c_str();
    bool modded=Word(0x18f0800)==task;
    Require(modded || Word(0x18f07fc)==task);
    Require(!std::strcmp(label,modded ? "ModGameRules Loader":"GameRules Loader") ||
            !std::strcmp(label,modded ? "Mod Game Rules Deleter":"Game Rules Deleter"));
    Word(state+0x48)=2;
    Require((Call(0x415430,{0,state+0x28},{P(&state)})&255)==1);
    Word(state+0x48)=4;
}
static __attribute__((naked)) void Start() {
    asm volatile("pushl %esi; call _RunRuleWorker; addl $4,%esp; ret");
}
static __attribute__((naked)) void Wait() {
    asm volatile("pushl %eax; call _RunRuleWorker; addl $4,%esp; ret");
}

struct Original {
    script32::State vm;
    Original() {
        runtime32::loads=runtime32::evictions=0;
        Require(watch32::Empty());
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),reinterpret_cast<char*>(Word(p+8)),
                                     reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    void Queue() { Call(0xa8d830); }
    void Unload(bool modded) { Call(modded ? 0xa8db00:0xa8da10); }
    U Loads() {
        Require(runtime32::loads==runtime32::evictions && !watch32::Empty());
        return runtime32::loads;
    }
    void Resume(bool direct) {
        if (direct) Require(!Call(0xa8efe0));
        else blueprint32::Run(vm,"assert(select('#',ResumeBackgroundLoadingThread())==0)");
        Require(*reinterpret_cast<unsigned char*>(0x18ca637)==1);
    }
    U Resolve(const std::string& mods) {
        reftest::Text input;
        input.assign(mods.data(),U(mods.size()));
        U p=Call(0xa8d980,{P(&input)});
        Require(p==(mods.size()>=5 ? 0x18f07f8:0x18f07f4) && !Word(p+8));
        if (!Word(p)) return 0;
        bool modded=p==0x18f07f8;
        runtime32::Run(Word(p),modded ? "assert(__active_mods==nil)":"assert(type(__active_mods)=='table')");
        return modded ? 2:1;
    }
    void FinalQueue(int i) {
        Unload(false); Unload(true);
        Require(!Resolve("") && !Resolve("12345") && watch32::Empty());
        if (!(i&1)) *reinterpret_cast<unsigned char*>(0x18ca637)=0;
        Queue();
    }
    ~Original() {
        for (U f:{0x10be2b0,0x10be290,0x10be270,0x10be250}) Call(f);
        for (U p:{0x18f07f4,0x18f07f8,0x18f07fc,0x18f0800}) Word(p)=0;
        *reinterpret_cast<unsigned char*>(0x18ca637)=0;
        Require(watch32::Empty());
    }
};
void Prepare() {
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    runtime32::Install();
    for (U f:{0x5acf10,0x5b2f50,0x5b2fe0,0x106a3b0,0x106b300,0x106b320,
              0x106b330,0x106b340,0x106b350,0x106b360,0x1066560,0x108d620,
              0x108d630,0x108d640,0x108d650,0x108d880}) Call(f);
    HookJump(0x414f20,reinterpret_cast<void*>(Start));
    HookJump(0x415200,reinterpret_cast<void*>(Wait));
}
} // namespace rulepreload

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    rulepreload::Prepare();
    return rulepreload::Run<rulepreload::Original>(argc,argv);
}
