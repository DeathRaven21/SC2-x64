#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "../summarynext_fixture.h"

namespace summarynext {
using stats32::Text;
constexpr U self=0x18f32d8;
static U wrapper;
static U __cdecl State() { return wrapper; }

struct Original {
    script32::State vm;
    Original() {
        wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(State));
        stats32::PrepareValues(true);
        Check(!vm.Run(setup));
        Check(Call(0xbbcb40)==self);
    }
    ~Original() { Call(0xbbcbd0); }
    bool Next(Trial t,std::string& out) {
        Check(!vm.Run(t.Init().c_str()));
        auto& current=*reinterpret_cast<Text*>(self+8);
        stats32::Take(current);
        stats32::Init(current,t.Current().c_str());
        Call(0x4a1990,{self+0x24});
        Call(0x46f8c0,{},{vm.Get(),P("campaign")});
        Call(0x46f450,{0,self+0x24},{wrapper,U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Text result;
        stats32::Init(result,out.c_str());
        bool success=Call(0xbbf990,{},{P(&result)})&255;
        out=stats32::Take(result);
        Check(!vm.Top());
        return success;
    }
};
} // namespace summarynext

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return summarynext::Run<summarynext::Original>(argc,argv);
}
