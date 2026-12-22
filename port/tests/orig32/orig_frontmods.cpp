#include "blueprint.h"
#include "../frontmods_fixture.h"

namespace frontmods {
using bvser32::Word;
struct Original {
    script32::State state;
    Original() { Word(0x18ca654)=P(state.wrapper); }
    ~Original() { Word(0x18ca654)=0; }
    void Script(const std::string& code) { blueprint32::Run(state,code); }
    void Assign(const char* key) {
        U globals[5]{},table[5]{},value[5]{};
        Call(0xed2c40,{0,P(state.wrapper)},{P(globals)});
        Call(0x46f3a0,{0,P(globals)},{P(table),P("root")});
        Call(0x46f3a0,{0,P(globals)},{P(value),P("value")});
        Call(0xeccea0,{0,P(table)},{P(key),P(value)});
        for (auto* p:{value,table,globals}) Call(0x422870,{0,P(p)});
        Check(!state.Top());
    }
    void Update(bool load) {
        Call(0xecf870,{},{state.Get(),P("guard")});
        Call(load?0xc4c5e0:0xc4c7e0);
        Check(state.Top()==1 && std::string(reinterpret_cast<const char*>(Call(0x41b060,{},{state.Get(),1})))=="guard");
        Call(0x426690,{},{state.Get(),1});
    }
    std::string Result() { return blueprint32::Result(state); }
};
} // namespace frontmods
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return frontmods::Run<frontmods::Original>(argc,argv);
}