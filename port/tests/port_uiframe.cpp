#include "mauiframe_native.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/UserResearch.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "uiframe_fixture.h"

namespace mauitest {
struct Native : FrameRoot,CClientManagerImpl {
    CMarshaller send{*this};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    UserArmy army;
    UserArmyContext player{0};
    std::unique_ptr<UserWorldInput> input;
    Console registry;
    UIConsole console{registry,view};
    Native() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { Check(false); }
    void Start(const Plan& p) {
        if (!p.n) for (auto cmd:commands) {
            auto* c=registry.Find(cmd.name);
            Check(c && Console::Get().Find(cmd.name));
            std::printf("%s %s\n",c->Name(),c->Help());
        }
        input=std::make_unique<UserWorldInput>(world,services,*frame);
        view.lua=vm.Get();
        view.session=p.Session()?&driver:nullptr;
        view.army=p.Focus();
        orders.player=&player;
        army.mConstant.mIndex=p.Id();
        player.armies={p.Army()?&army:nullptr};
        console.frames={p.Primary()?frame:nullptr,nullptr,p.Secondary()?frame:nullptr};
        console.dumpUnderCursor=[this,p] { frame->DumpAt(p.X(),p.Y()); };
    }
    void CommandText(const char* cmd) {
        registry.Execute(cmd);
        Check(!lua_gettop(vm.Get()));
    }
    void Stop() {
        console.dumpUnderCursor={};
        console.frames.clear();
        input.reset();
        Check(frame.use_count()==1);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    mauitest::Sink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return mauitest::Compare<mauitest::Native>(argc>1?std::atoi(argv[1]):256);
}
