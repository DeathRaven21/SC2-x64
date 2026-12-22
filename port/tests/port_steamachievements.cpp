#include "SteamAchievements.h"
#include "ScriptState.h"
#include "steamachievements_fixture.h"
extern "C" {
#include <lua.h>
}

namespace steamachievements {
using namespace Moho;
static SteamProfileServices Provider() {
    SteamProfileServices host;
    host.watch=[](SteamProfileCallback& cb,Id token,bool active) {
        Watch(cb.Id(),cb.Size(),token,active);
    };
    host.appId=[] { return trial.App(); };
    host.currentUser=[] { return trial.UserId(); };
    host.enabled=[] { return trial.Enabled(); };
    host.hasStats=[] { return trial.Stats(); };
    host.hasUser=[] { return trial.User(); };
    host.loggedOn=[] { return trial.LoggedOn(); };
    host.request=Request;
    host.readAchievement=Earned;
    host.attribute=Text;
    host.setAchievement=Set;
    host.store=Store;
    return host;
}
struct Native {
    SteamAchievements data{Provider()};
    LuaInitGroups groups;
    SteamAchievementBindings bindings{groups,[&] { return trial.Owner()?&data:nullptr; }};
    ScriptState vm;
    Native() {
        auto watch=Provider().watch;
        auto ignore=[](const void*,bool) {};
        SteamProfileCallback stored(SteamProfileCallback::Stored,watch,ignore);
        SteamProfileCallback earned(SteamProfileCallback::AchievementStored,watch,ignore);
        SteamProfileCallback pending(SteamProfileCallback::Received,watch,ignore);
        stored.Register();
        earned.Register();
        pending.Set(trial.Token(28));
        pending.Set(trial.Token(29));
        groups.user.Apply(vm.Get());
    }
    void Forms() {
        for (auto* p=groups.user.First();p;p=p->Next()) Form(p->Name(),p->Category(),p->Help());
    }
    bool RequestAgain() { return data.Request(); }
    Id Pending() { return data.Received().Pending(); }
    bool Ready() { return data.Ready(); }
    void Receive(Event& e) { data.Received().Run(&e); }
    void Receive(Event& e,Id token) { data.Received().Run(&e,true,token); }
    void Stored(Event& e) {
        if (trial.i&1) {
            data.Stored().Run(&e,true,17);
            data.AchievementStored().Run(&e);
        } else {
            data.Stored().Run(&e);
            data.AchievementStored().Run(&e,true,17);
        }
    }
    void Apply() {
        if (trial.Owner()) data.Set(trial.Key());
        auto script="assert(select('#',DisplayAchievementScreen())==0 and "
                    "select('#',SetOnlineAchievement("+trial.Argument()+"))==0 and "
                    "select('#',SaveOnlineAchievements())==0)";
        Check(!vm.Run(script,"@achievements") && !lua_gettop(vm.Get()));
    }
    void Show() {
        std::printf(" %u.%llx",Ready(),(unsigned long long)Pending());
        U i=0;
        for (auto& item:data.Entries()) Row(i++,item.key,item.achieved,item.name,item.description);
    }
};
} // namespace steamachievements
int main(int argc,char** argv) { return steamachievements::Run<steamachievements::Native>(argc,argv); }
