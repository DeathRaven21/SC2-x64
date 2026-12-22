#include "usertime_fixture.h"
#include "UserSessionLua.h"
#include "GameRules.h"
#include "SharedRandom.h"
#include "UserFrame.h"
#include "ClientManager.h"
#include "ScriptState.h"
#include "gpg/Time.h"
extern "C" {
#include <lua.h>
}

namespace usertime {
using namespace Moho;
struct Player {
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    std::unique_ptr<UserFrameReceiver> frames;
    SharedRandom random{seed,0};
    LuaInitGroups groups;
    UserSessionLuaBindings forms{groups,orders,&random};
    ScriptState ui;

    Player() {
        orders.rules=&rules;
        frames=std::make_unique<UserFrameReceiver>(orders,128,128);
        view.lua=ui.Get();
        groups.user.Apply(ui.Get());
        gpg::time::gFrequency=10000000;
        gpg::time::gSecondsPerTick=1e-7f;
    }
    U Read(const char* name) {
        auto* L=ui.Get();
        lua_getglobal(L,name);
        Check(lua_isnumber(L,-1));
        U value=Bits(lua_tonumber(L,-1));
        lua_pop(L,1);
        return value;
    }
    void Sample(Time t) {
        SimFrame next;
        next.mTick=t.Tick();
        next.mTickComplete=(t.i&1)!=0;
        frames->ApplyAt(next,t.Fraction());
        Check(frames->tickComplete==next.mTickComplete);
        gpg::time::gLastTicks=t.Last();
        Check(!ui.Run(probe,"@session") && !lua_gettop(ui.Get()));
        std::printf("%08x %08x %08x",Bits(frames->GameTime()),
                    Bits(frames->Clock().GetGameTimeSeconds()),Bits(float(frames->tick)));
    }
};
} // namespace usertime
int main(int argc,char** argv) { return usertime::Run<usertime::Player>(argc,argv); }
