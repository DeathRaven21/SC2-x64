#include "rules_states.h"
#include "../rulewatch_fixture.h"

namespace rulewatch {
using namespace states32;
static U __thiscall Convert(void*,U text,const char* path) {
    std::memset(reinterpret_cast<void*>(text),0,28);
    Word(text+24)=15;
    auto value=Map(path);
    return Call(0x405770,{0,text},{P(value.c_str()),U(value.size())});
}
static std::int64_t __cdecl Ticks() { return time; }
static bool capture;
static void __cdecl Message(const char* format,const char* text) {
    if (!capture) return;
    std::printf(format,text);
    std::putchar('\n');
}
static void Hooks() {
    static U methods[]{0,0,0,0,P(reinterpret_cast<void*>(Convert))};
    static U table=P(methods),vfs[23]{};
    vfs[22]=P(&table);
    Word(0x18ca488)=P(vfs);
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Message));
    Word(0x18f9c50)=1;
    Word(0x18f9c48)=Word(0x18f9c4c)=0;
    Word(0x18ca790)=1000;
    Word(0x18ca794)=0;
    Word(0x18ca78c)=floats::Bits(0.001f);
    for (unsigned f:{0x5b3de0u,0x5b7f20u}) {
        U head[2]{},node[2]{P(head),P(head)};
        head[0]=head[1]=P(node);
        Call(f,{P(node)});
        Require(head[0]==P(head) && head[1]==P(head) && node[0]==P(node) && node[1]==P(node));
    }
}
struct Driver {
    U rules=Make(init);
    script32::State targets[2];
    Driver() {
        for (auto& state:targets) Call(0x5b4d60,{0,rules},{P(state.wrapper)});
        Apply(rules,42,"input={}");
        capture=true;
    }
    ~Driver() {
        capture=false;
        for (auto& state:targets) Call(0x5b5a00,{0,rules},{P(state.wrapper)});
        Drop(rules);
    }
    void Event(const char* path,U action) {
        watch32::SendEvent(reinterpret_cast<watch32::Listener*>(rules+4),path,action,0);
    }
    void Step(U which) {
        Call(0x5b5390,{0,rules},{P(targets[which].wrapper)});
        Require(!Current() && !Control() && !Word(rules+0x34));
        auto& attached=List(rules);
        std::printf("%u %u %u ",time,attached.first[0].size,attached.first[1].size);
        U end=rules+0x1f0;
        for (U p=Word(end+4);p!=end;p=Word(p+4)) {
            auto* path=reinterpret_cast<stats32::Text*>(p+12);
            Pending(floats::FromBits(Word(p+8)),path->c_str(),Word(p+40));
        }
        std::putchar('\n');
    }
    void Finish() {
        U L=State(rules);
        Call(0x46f8c0,{},{L,P("log")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Require(Word(rules+0x1f4)==rules+0x1f0);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    states32::Install();
    rulewatch::Hooks();
    return rulewatch::Run<rulewatch::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
