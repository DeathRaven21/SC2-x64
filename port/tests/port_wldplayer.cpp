#include "WldPlayerState.h"
#include "LuaTransfer.h"
#include "HeightMap.h"
#include "UserEntityInsert.h"
#include "gpg/DListNode.h"
#include "ScriptState.h"
#include "ScrDiskWatcher.h"
#include "SessionLaunch.h"
#include "wldplayer_fixture.h"
extern "C" {
#include <lua.h>
}

namespace wldplayer {
using namespace Moho;
struct Native {
    ScriptState ui,world;
    CDiskWatchHost watch;
    Native() {
        gpg::DListNode head,a,b;
        a.MoveToTailOf(&head);
        b.MoveToTailOf(&head);
        for (int repeat=0;repeat<2;++repeat) {
            a.Unlink();
            Check(a.Empty() && head.mNext==&b && b.mPrev==&head);
        }
        b.Unlink();
        UserEntityMap index;
        InsertUserEntity(index,2,nullptr);
        Check(index.size()==1);
        index.clear();
        Check(index.empty());
        auto owner=std::make_shared<int>(1);
        std::weak_ptr<int> first=owner,second=owner;
        owner.reset();
        Check(first.expired() && second.expired());
        first.reset();
        Check(second.expired());
        second.reset();
    }
    static void Run(ScriptState& vm,const std::string& text) {
        if (vm.Run(text,"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(vm.Get(),-1));
            Check(false);
        }
        Check(!lua_gettop(vm.Get()));
    }
    static std::string Result(ScriptState& vm,const char* code) {
        Run(vm,code);
        lua_getglobal(vm.Get(),"result");
        Check(lua_type(vm.Get(),-1)==LUA_TSTRING);
        std::string result=lua_tostring(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        return result;
    }
    void Session(Case c) {
        Run(ui,shared);
        Run(world,game);
        Run(world,c.Scenario());
        LaunchInfoNew info;
        info.mArmies.resize(c.Armies());
        info.mUnknown68=int(c.Focus());
        info.mUnknown88=c.Flag88();
        info.mUnknown98=c.Bets();
        lua_getglobal(world.Get(),"template");
        info.mScenarioInfo=LuaEncode(LuaObject(world.Get(),-1));
        lua_pop(world.Get(),1);
        SessionRestartData start;
        start.name="WorldSession";
        start.localIndex=c.Index();
        start.createReplay=c.Flag24();
        start.replay=c.Replay();
        start.restrictSpeed=c.Flag26();
        start.sources.push_back({c.Index(),"SessionSource",0});
        HeightMap height(c.Width(),c.Height());
        c.SetMap(height);
        STIMap map(height);
        Check(watch.Empty());
        {
            WldPlayerState owner(info,start,map,world.Get(),ui.Get(),&watch);
            Check(!watch.Empty() && ScrDiskWatcherTask::InstanceCount()==1);
            Check(owner.flag530==c.Flag88() && owner.placement.checkPlacement && owner.betsEnabled==c.Bets());
            Check(owner.start.sources.size()==1 && owner.start.sources[0].mName=="SessionSource");
            Check(owner.scene.map==&map && owner.placement.map==&map);
            Check(owner.placement.buildTemplate==&owner.buildTemplate && !owner.buildTemplate.mTemplate.size());
            Check(owner.scenario.Push());
            lua_setglobal(world.Get(),"scenario");
            const U flags=U(start.replay)|(U(start.createReplay)<<8)|(U(start.restrictSpeed)<<16)|
                          (U(owner.allowObservers)<<24);
            Describe(U(owner.armyCount),owner.start.localIndex,flags,owner.focus,owner.focus,
                     &owner.center,Result(ui,summarize),Result(world,inspect));
        }
        Check(watch.Empty() && !ScrDiskWatcherTask::InstanceCount());
    }
};
} // namespace wldplayer
int main(int argc,char** argv) { return wldplayer::Run<wldplayer::Native>(argc,argv); }
