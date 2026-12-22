#include "userpick_native.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GpNavConsole.h"
#include "../src/moho/NavigationConsole.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UserPicking.h"
#include "navpick_fixture.h"
#include <optional>

namespace navpick {
using namespace Moho;
struct Player : Native {
    Console registry;
    NavigationDebugCommands selection{registry};
    CameraList cameras;
    GpNavConsole overlay{registry,view,selection,cameras};
    CConFunc dbg{registry,"dbg","",[](const ConsoleArgs& args) {
        Verify(args.size()==2);
        Toggle(args[1].c_str());
    }};
    Sim sim;
    EntityDB entities;
    Unit units[4];
    NavigationManager manager;
    std::optional<GpNavConsole::Session> binding;
    NavigationAgent* agents[4]{};
    explicit Player(const Input& p,const Case& c) : Native(c) {
        if (!p.i) {
            for (auto* name:{"gpnav_Overlay","ui_SelectTolerance"}) {
                auto* cmd=registry.Find(name);
                Verify(cmd && Console::Get().Find(name));
                std::printf(" %s %s",cmd->Name(),cmd->Help());
            }
            Verify(draw::SelectTolerance==4);
        }
        registry.Execute(p.i&8?"ui_SelectTolerance 11":"ui_SelectTolerance 4");
        Verify(draw::SelectTolerance==(p.i&8?11.f:4.f));
        sim.mEntities=&entities;
        sim.mGroupPlanner=&manager;
        binding.emplace(overlay,sim);
        binding->camera=&camera;
        binding->distance=distance;
        for (U k=0;k<4;++k) {
            auto& u=units[k];
            u.mConstant.mEntity={ids[k]};
            if (p.Exists(k)) Verify(entities.Index(u));
            auto* agent=agents[k]=&manager.CreateAgent({0,0},{1,0},&u);
            agent->mDebugFlags=Input::Marker(k);
            if (p.Agent(k)) u.mNavigationAgent=agent;
            if (p.Select(k)) view.selected.try_emplace(k,orders.entities.at(ids[k]));
        }
        if (p.Resurrectable())
            receiver->FindUnit({1})->mUnitVariable.mUnknown20=1LL<<UNITSTATE_Resurrectable;
    }
    ~Player() {
        if (selection.debugAgent) {
            auto id=selection.debugAgent;
            Verify(manager.RemoveAgent(manager.Agent(id)));
            Verify(!selection.debugAgent);
        }
        binding.reset();
        Verify(!selection.manager && !sim.mDebugUnit.Get());
    }
    void Invoke(Vector3 pos,float dx,bool valid,bool active) {
        auto q=camera.Project(pos);
        view.pointerX=q.x+dx;
        view.pointerY=q.y;
        view.session=active?&driver:nullptr;
        binding->cursorValid=valid;
        registry.Execute("gpnav_Overlay");
        auto* unit=sim.mDebugUnit.Get();
        std::printf(":%u/%x",selection.debugAgent,unit?unit->GetId().value:~0u);
        for (auto* a:agents) std::printf(" %x",a->mDebugFlags);
    }
};
} // namespace navpick
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return navpick::Run<navpick::Player>(argc>1?std::atoi(argv[1]):512);
}
