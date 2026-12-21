#include "navdebug_fixture.h"
#include "../src/moho/NavigationConsole.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/NavigationLayout.h"
#include "../src/moho/ThreadDispatch.h"

namespace navdebug {
using namespace Moho;

struct Handler final : IConOutputHandler {
    void Output(const char* text) override { navdebug::Output(0,text); }
};
struct Native {
    NavigationManager manager;
    Console console;
    NavigationDebugCommands commands{console};
    NavigationAgent* agent=nullptr;
    std::shared_ptr<NavigationGroup> group,other;
    std::shared_ptr<PlannedRoute> route;
    std::uint8_t values[64]{};
    PathGrid grid{8,8,{},values};
    Native() { commands.manager=&manager; }
    ~Native() {
        group->mState.mRoute.reset();
        agent->mRoutes[0].reset();
        agent->mRoutes[1].reset();
        agent->mCosts=nullptr;
        route->State().mDirections=nullptr;
    }
    void Run(const char* input) { console.Execute(input); }
    void Prepare(U i) {
        group=manager.CreateGroup().lock();
        agent=&manager.CreateAgent({1,2},{0,1});
        agent->mTag=std::uint8_t(i%9);
        agent->JoinGroup(group);
        manager.Paths().CreateCosts(PMT_Land_Small_Water_Surface,8,8);
        route=manager.Paths().Create(PMT_Land_Small_Water_Surface,{2,3},0);
        route->State().mFlags18=0x20;
        group->mFlags=2;
    }
    void Settings() {
        Out(commands.logRequests);
        Out(Bits(manager.SlotCushion()));Out(Bits(manager.SlotGridSize()));
        Out(Bits(group->mState.mUnknown50));Out(group->mFlags);
        Out(manager.Paths().PriorityEnabled());Out(manager.Paths().ReuseEnabled());
        Out(route->State().mFlags18);
        group->mFlags&=~8u;
    }
    void Join(U i) {
        other=manager.CreateGroup().lock();
        Out(Bits(other->mState.mUnknown50));
        for (U j=0;j<i%8+1;++j) {
            auto& a=manager.CreateAgent({float(j),0},{0,1});
            a.mRadius=float((i*31+j*13)%48+1)*.125f;
            Out(group->SlotWidth(a.mRadius));
            a.JoinGroup(group);
        }
    }
    void Layout() {
        BuildFormationRows(*group);
        auto& state=group->mState;
        Out(group->mFlags);Out(state.mUnknown54);Out(Bits(group->mUnknown58));
        for (U i:state.mOrder) {
            auto& slot=state.mSlots[i];Out(slot.mSize);Out(slot.mUnknown09);
            Out(Bits(slot.mOffset.x));Out(Bits(slot.mOffset.z));
        }
    }
    void Select(U mode,U i) {
        commands.debugAgent=agent->mAgentId;
        agent->mCosts=mode ? &grid:nullptr;
        agent->mRoutes[0]=mode==2 || mode==3 ? route:nullptr;
        agent->mRoutes[1]=mode==4 ? route:nullptr;
        auto& s=route->State();
        s.mDirections=mode>=3 ? &grid:nullptr;
        if (mode>=3) group->mState.mRoute=route;
        if (mode==4) {
            s.mStarts[agent->mAgentId]={{2,3},0xffff};
            s.mStarts[10+i]={{4,5},0xffff};
        }
    }
    void Inspect() {
        Out(unsigned(route->State().mStarts.size()));
        Out(agent->mRoutes[0]!=nullptr);Out(agent->mRoutes[1]!=nullptr);
        Out(unsigned(manager.Paths().Order().size()));
    }
};

int Main(int argc,char** argv) {
    MainThreadDispatcher().RegisterCurrentThread();
    Handler handler;
    AddConsoleOutputHandler(handler);
    NavigationManager isolated;
    Console registry;
    {
        NavigationDebugCommands entries(registry);
        for (auto name:commands) {
            auto* e=registry.Find(name);
            auto* global=Console::Get().Find(name);
            if (!e || !global || std::strcmp(e->Help(),global->Help())!=0) return 1;
            std::printf("%s %s\n",e->Name(),e->Help());
        }
    }
    for (auto name:commands) if (registry.Find(name)) return 1;
    auto& global=NavigationDebugCommands::Get();
    if (global.manager || global.debugAgent || global.logRequests) return 1;
    int result=Run<Native>(argc,argv);
    if (isolated.SlotGridSize()!=1 || isolated.SlotCushion()!=1.5f) return 1;
    return result;
}
} // namespace navdebug
int main(int argc,char** argv) { return navdebug::Main(argc,argv); }