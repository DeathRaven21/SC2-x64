#include "statvalues.h"
#include "blueprint.h"
#include "../skirmishaitypes_fixture.h"

namespace skirmishaitypes {
using stats32::Text;
using U=unsigned;
static script32::State* state;
static bool failed;
static U __cdecl Lua() { return P(state->wrapper); }
static U __cdecl Load(const char* path,U* env) {
    if (std::strcmp(path,"/lua/ui/lobby/aitypes.lua") || state->Run("step()","@types")) std::abort();
    if (failed) return 0;
    U table[5]{};
    blueprint32::Get(Lua(),table,"lobby");
    Call(0x426620,{0,P(env)},{P(table)});
    Call(0x422870,{0,P(table)});
    return 1;
}
struct Original {
    script32::State vm;
    Original() { state=&vm; }
    void Script(const std::string& code) { if (vm.Run(code.c_str(),"@types")) std::abort(); }
    void Init() {}
    void Fail(bool value) { failed=value; }
    U Length() { return Call(0xc7ae20); }
    U Count() { return Call(0xc7bee0); }
    std::vector<std::string> Names() {
        U list[4]{};
        std::vector<std::string> result;
        Call(0xc7b7b0,{},{P(list)});
        if (list[1]) {
            for (U m=list[1];m!=list[2];m+=sizeof(Text))
                result.emplace_back(reinterpret_cast<Text*>(m)->c_str());
            Call(0x40f330,{list[1],0,0,0,0,list[2]},{0});
            Call(0xbbc8a0,{},{list[1]});
        }
        return result;
    }
    std::string Key(U index) {
        Text result{};
        Call(0xc7afc0,{},{P(&result),index});
        return stats32::Take(result);
    }
    int Index(const std::string& key) {
        Text input{};
        stats32::Init(input,key.c_str());
        int where=int(Call(0xc7bb50,{},{P(&input)}));
        Call(0x4034a0,{0,P(&input)});
        return where;
    }
    std::string Name(const std::string& key) {
        Text input{},result{};
        stats32::Init(input,key.c_str());
        Call(0xc7b300,{0,P(&input)},{P(&result)});
        Call(0x4034a0,{0,P(&input)});
        return stats32::Take(result);
    }
    void Check() { if (vm.Top()) std::abort(); }
};
} // namespace skirmishaitypes

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace skirmishaitypes;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    HookJump(0xac1100,reinterpret_cast<void*>(Lua));
    HookJump(0x503090,reinterpret_cast<void*>(Load));
    return Run<Original>(argc,argv);
}
