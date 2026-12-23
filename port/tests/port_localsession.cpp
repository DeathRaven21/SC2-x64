#include "LocalSessionLaunch.h"
#include "GameTime.h"
#include "LuaTable.h"
#include "ScriptState.h"
#include "gpg/Platform.h"
#include "localsession_fixture.h"
extern "C" {
#include <lua.h>
}

static std::int64_t ticks=3072;
void PLAT_QueryPerformanceCounter(std::int64_t* p) { *p=ticks; }
void PLAT_QueryPerformanceFrequency(std::int64_t* p) { *p=1024; }

namespace localsession {
using namespace Moho;
struct Native : IClientEvents {
    void OnGameSpeed(IClient& client,int speed) override {
        std::printf("s%u=%d ",unsigned(client.mIndex),speed);
    }
    ScriptState vm;
    Native() {
        // The menus read the game clock before the first local match.
        Check(GameTicks()==0);
        auto* L=vm.Get();
        for (auto bad:{"scenarioInfo={}","scenarioInfo={map='m'},playerName=false"}) {
            Check(!vm.Run(std::string("setup={teamInfo={},RandomSeed=0,")+bad+"}","@fixture"));
            lua_getglobal(L,"setup");
            LuaObject setup(L,-1);
            lua_pop(L,1);
            bool error=false;
            try { CreateLocalSessionLaunch(setup); }
            catch (const LuaRuntimeError&) { error=true; }
            Check(error && !lua_gettop(L));
        }
    }
    void Test(U i) {
        ticks=Ticks(i);
        Check(*gpg::time::GetStartTicks()==GameTimer().mStart);
        auto* L=vm.Get();
        Check(!vm.Run(Script(i),"@fixture"));
        lua_getglobal(L,"setup");
        LuaObject setup(L,-1);
        lua_pop(L,1);
        auto launch=CreateLocalSessionLaunch(setup);
        auto& info=*launch->mInfo->AsNew();
        Check(!info.mUnknown68 && !info.mUnknown88 && !launch->mLocalIndex);
        Check(!launch->mReplay && !launch->mFlag26);
        for (auto& army:info.mArmies)
            Check(army.mCommandSources.Count()==1 && army.mCommandSources.GetNext(~0u)==0);
        auto& mgr=*launch->mClients;
        Check(mgr.ClientCount()==1 && mgr.LocalClient());
        mgr.SetEvents(this);
        std::printf("%d ",mgr.GameSpeed());
        for (int speed:{1,-2,0}) {
            mgr.RequestGameSpeed(speed);
            std::printf("%d ",mgr.GameSpeed());
        }
        Show(info.mRandomSeed,U(info.mArmies.size()),launch->mFlag24,launch->mName,mgr.LocalClient()->mNickname);
        Bytes(info.mScenarioInfo);
        Bytes(info.mScenarioMods);
        for (auto& team:info.mTeamInfo) Bytes(team);
        Check(!lua_gettop(L));
    }
};
} // namespace localsession

int main(int argc,char** argv) { return localsession::Run<localsession::Native>(argc,argv); }
