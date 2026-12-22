#include "statvalues.h"
#include "script_state.h"
#include "bvser.h"
#include "../matchcatalog_fixture.h"

namespace matchcatalog {
using bvser32::Word;
using stats32::Text;
script32::State* state;
void __cdecl Once() {}
U __cdecl State() { return P(state->wrapper); }
void __thiscall Files(void*,const char* path,const char* mask,U recurse,U* list) {
    Check(!std::strcmp(path,"/maps") && !std::strcmp(mask,"*_scenario.lua") && recurse);
    for (auto& name:Paths()) {
        Text text{};
        stats32::Init(text,name.c_str());
        Call(0x414940,{P(list)},{P(&text)});
        Call(0x4034a0,{0,P(&text)});
    }
}
Text* __thiscall Resolve(void*,Text* out,const char* name,U info) {
    Check(!info);
    stats32::Init(*out,name);
    return out;
}
void __cdecl Read(U,U,U,U begin,U end,U) {
    Check(end-begin==2*sizeof(Text));
    auto* files=reinterpret_cast<Text*>(begin);
    Check(!std::strcmp(files[0].c_str(),"/lua/dataInit.lua"));
    Check(!state->Run(("scan('"+std::string(files[1].c_str())+"',current)").c_str()));
    Call(0x40f330,{begin,0,0,0,0,end},{0});
    Call(0xbbc8a0,{},{begin});
}
bool __cdecl Colors(const char* path,U env) {
    if (!Open(path)) return false;
    auto L=state->Get();
    Call(0x46f8c0,{},{L,P("colors")});
    Call(0x4267e0,{0,env});
    Check(!Call(0xececf0,{},{L,1,0,0}));
    return true;
}
struct Original {
    U disk[24]{},table[7]{},vt=P(table);
    U storage[0x2b4/4]{},lists[5][4]{};
    script32::State vm;
    Original() {
        state=&vm;
        Check(P(lists)-P(storage)==0x2b4);
        table[3]=P(reinterpret_cast<void*>(Resolve));
        table[6]=P(reinterpret_cast<void*>(Files));
        disk[0x58/4]=P(&vt);
        Word(0x18ca488)=P(disk);
    }
    ~Original() { Word(0x18ca488)=0;state=nullptr; }
    void Script(const std::string& code) { Check(!vm.Run(code.c_str(),"@catalog")); }
    void Scan() {
        Call(0xc45e00,{},{P(storage)});
        Check(!vm.Top());
    }
    void Report() const {
        for (auto& list:lists) {
            std::printf(" %u",U(list[2]-list[1])/28);
            for (U p=list[1];p!=list[2];p+=28) Entry(reinterpret_cast<Text*>(p)->c_str());
        }
    }
    std::string Flag(int faction,int color) {
        Text out{};
        Check(Call(0xc468c0,{0,U(faction)},{P(&out),U(color)})==P(&out) && !vm.Top());
        return stats32::Take(out);
    }
    void Clear() {
        for (auto& list:lists) {
            Call(0x40f410,{0,0,0,0,P(list)});
            Call(0x40f270,{P(list)});
        }
    }
};
} // namespace matchcatalog
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace matchcatalog;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0xac1100,reinterpret_cast<void*>(State));
    HookJump(0x503590,reinterpret_cast<void*>(Read));
    HookJump(0x503090,reinterpret_cast<void*>(Colors));
    return Run<Original>(argc,argv);
}