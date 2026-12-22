#include "custom_ai_load.h"
#include "../customaiplayer_fixture.h"

namespace customaiplayer {
using customaidefs::Byte;
static bool available;
static U reads;
static U __cdecl Read(const char* path,U env) {
    U wrapper=campaignmenu::wrapper;
    Check(!std::strcmp(path,"/lua/common/GameColors.lua"));
    ++reads;
    if (!available) return 0;
    U state=Field(wrapper+28),object[5]{};
    Call(0x46f8c0,{},{state,P("palette")});
    Call(0x46f450,{0,P(object)},{wrapper,~0u});
    Call(0x426620,{0,env},{P(object)});
    Call(0x426690,{},{state,1});
    Call(0x41f710,{0,P(object)});
    return 1;
}
struct Original {
    script32::State vm;
    Original() {
        campaignmenu::wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(campaignmenu::State));
        HookJump(0x503090,reinterpret_cast<void*>(Read));
        Check(!vm.Run(setup));
    }
    void Test(Case t) {
        customaiload::Session session;
        for (U j=0;j<t.Count();++j) {
            gsmgame::PlayerPair p{j,{}};
            U node=P(&p.data);
            Field(node+0x10)=t.Id(j);
            Field(node+0x1c)=t.Color(j);
            Byte(node+0x2b)=t.Skip(j);
            U out[2]{};
            Call(0xadd560,{P(&session.game)+0x18,0,0,0,P(out)},{P(&p)});
            Check(out[0] && (out[1]&255));
        }
        Check(!vm.Run(t.Init().c_str()));
        reads=0;
        available=t.Available();
        U game[0x1b8/4]{};
        Call(0xa798a0,{0,0,0,0,0,P(&session.game)},{P(game)});
        Regs r{};
        call_orig(0xc78720,&r,game,0x1b8/4);
        U id=r.eax;
        U count=Call(0xc7a100,{0,U(t.Faction())});
        U color=Call(0xc78f10,{},{U(t.Faction())});
        Check(!vm.Top());
        Result(t.i,id,count,color,reads);
    }
};
} // namespace customaiplayer

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return customaiplayer::Run<customaiplayer::Original>(argc,argv);
}