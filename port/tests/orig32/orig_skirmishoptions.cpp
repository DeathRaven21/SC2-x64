#include "statvalues.h"
#include "blueprint.h"
#include "../skirmishoptions_fixture.h"

namespace skirmishoptions {
using stats32::Text;
using U=unsigned;
static script32::State* state;
static U __cdecl Lua() { return P(state->wrapper); }
static U __cdecl Load(const char* path,U* env) {
    if (std::strcmp(path,"/lua/ui/lobby/aitypes.lua")) std::abort();
    U table[5]{};
    blueprint32::Get(Lua(),table,"lobby");
    Call(0x426620,{0,P(env)},{P(table)});
    Call(0x422870,{0,P(table)});
    return 1;
}
struct Original {
    script32::State vm;
    Original() { state=&vm; }
    void Script(const std::string& code) { if (state->Run(code.c_str(),"@lobby")) std::abort(); }
    void Read() {
        U n=Call(0xc7ae20),count=Call(0xc7bee0);
        std::printf("%u %u ",n,count);
        U list[4]{};
        Call(0xc7b7b0,{},{P(list)});
        if (list[1]) {
            for (U m=list[1];m!=list[2];m+=sizeof(Text))
                std::printf("%s|",reinterpret_cast<Text*>(m)->c_str());
            Call(0x40f330,{list[1],0,0,0,0,list[2]},{0});
            Call(0xbbc8a0,{},{list[1]});
        }
        for (U i=0;i<9;++i) {
            Text result{};
            Call(0xc7afc0,{},{P(&result),i});
            auto key=stats32::Take(result);
            auto search=std::string(i==8?"style":"Style")+std::to_string(i%8);
            Text input{};
            stats32::Init(input,search.c_str());
            int where=int(Call(0xc7bb50,{},{P(&input)}));
            Call(0xc7b300,{0,P(&input)},{P(&result)});
            Call(0x4034a0,{0,P(&input)});
            std::printf("%s:%d:%s|",key.c_str(),where,stats32::Take(result).c_str());
        }
        if (vm.Top()) std::abort();
    }
};
} // namespace skirmishoptions

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace skirmishoptions;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Load));
    return Run<Original>(argc,argv);
}
