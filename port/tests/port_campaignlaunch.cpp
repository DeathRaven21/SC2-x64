#include "campaignmenu_native.h"
#include "campaignlaunch_fixture.h"
#include "../src/moho/GameSessionManager.h"

namespace campaignlaunch {
using namespace Moho;
namespace d=campaigndisplay;

struct Native : campaignmenu::Native {
    Case trial{};
    bool frontend=false,current=false;
    GameSessionManager manager;
    Native() {
        host.activate=Activate;
        host.game.frontend=&frontend;
        host.focus=[&](ui::Element* e) { Check(!e);Focus(frontend); };
        host.preference=[&](const char* key) {
            d::Profile(key);
            auto* L=vm.Get();
            lua_getglobal(L,key);
            LuaObject result(L,-1);
            lua_pop(L,1);
            return result;
        };
        host.preferenceInt=[&](const char* name,int fallback) {
            d::Current(name,fallback);
            return trial.Current();
        };
        host.game.storePreference=[&](const char* key,const LuaObject& root) {
            Check(root.Push());
            auto* L=vm.Get();
            lua_getglobal(L,"profile");
            Check(lua_rawequal(L,-1,-2));
            lua_pop(L,2);
            Store(key);
        };
        host.currentSession=[&](auto* s) { return current && s==&manager; };
        host.game.openSession=[&](const char* name,const char* scenario) {
            Open(name,scenario);
            current=trial.Open();
            return current?&manager:nullptr;
        };
        host.game.elapsedTicks=[&] { Clock();return trial.Seed(); };
        host.game.submitGame=[&](auto& session,const GSMGameData& data,U owner) {
            Check(&session==&manager);
            Game(owner,data.mUnknown84.c_str(),data.mUnknown48.c_str(),data.mUnknown64.c_str(),
                 data.mUnknownBC,data.mUnknownD0,data.mUnknownDC,data.mUnknown40,data.mUnknown24,
                 data.mUnknownD1,data.mUnknownD4,data.mUnknownDD,data.mUnknown14,
                 data.mUnknown158,data.mUnknown15C,data.mUnknown28);
        };
        host.game.submitPlayer=[&](auto& session,const GSMPlayerData& player,U owner) {
            Check(&session==&manager);
            Player(owner,player.mUnknown10,player.mUnknown29,player.mUnknown30);
        };
        host.game.start=[&](auto& session,bool force) {
            Check(&session==&manager);
            campaignlaunch::Start(force);
            return trial.Start();
        };
    }
    bool Test(Case t) {
        trial=t;
        Check(!vm.Run(t.Init(),"@init"));
        host.game.updateProfile=t.Update()?Update:nullptr;
        host.game.flushPreferences=t.Flush()?Flush:nullptr;
        GSMGameData game;
        game.mUnknown28=t.i^3121;
        game.mUnknown40=321;
        game.mUnknownD1=true;
        GSMPlayerData player;
        player.mUnknown10=t.Owner();
        player.mUnknown29=t.Fallback();
        player.mUnknown30=t.i^5412;
        manager.Host(game,player);
        host.session=t.Manager()?&manager:nullptr;
        current=t.Valid();frontend=true;
        state.operation=t.Operation();state.faction=t.Faction();
        state.difficulty=t.Difficulty();state.skipNIS=t.NoNis();
        bool result=state.Launch();
        Check(!frontend && !lua_gettop(vm.Get()));
        Check(!vm.Run(t.Verify(),"@verify"));
        return result;
    }
};
} // namespace campaignlaunch

int main(int argc,char** argv) { return campaignlaunch::Run<campaignlaunch::Native>(argc,argv); }