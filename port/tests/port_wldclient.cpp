#include "WldClientEvents.h"
#include "ScriptState.h"
#include "ThreadDispatch.h"
#include "UIState.h"
#include "UIConsole.h"
#include "SimConsoleCommands.h"
#include "wldclient_fixture.h"
#include <thread>
#include <windows.h>
extern "C" {
#include <lua.h>
}

namespace wldclient {
using namespace Moho;
struct Native : IConOutputHandler {
    Console registry;
    SimConsoleContext view;
    UIConsole ui{registry,view};
    ScriptState vm;
    UIState current{ui,registry,vm.Get()};
    CClientManagerImpl manager{29,0,true};
    struct Base : IClientEvents {} base;
    CWldUiInterface events;
    bool playing=false;
    Native() {
        Check(!vm.Run(script,"@fixture"));
        MainThreadDispatcher().RegisterCurrentThread();
        AddConsoleOutputHandler(*this);
        events.Hooks().playing=[this] { return playing?&current:nullptr; };
        events.Hooks().user=[this] { return vm.Get(); };
        events.Hooks().payload=[](U id,const auto& bytes) { Payload(id,bytes.mBegin,U(bytes.Size())); };
    }
    ~Native() {
        // A queued callback must never dereference a departed UI owner.
        {
            CWldUiInterface temporary;
            temporary.Hooks().user=[]()->lua_State* { std::abort(); };
            temporary.Hooks().playing=[]()->UIState* { std::abort(); };
            CNullClient client(manager,"retired",1,9,{},0);
            temporary.OnDisconnected(client);
            temporary.OnGameSpeed(client,5);
            temporary.OnPayload(client,{});
        }
        while (SleepEx(0,TRUE)==WAIT_IO_COMPLETION) {}
    }
    void Output(const char* text) override {
        Check(MainThreadDispatcher().IsCurrentThread());
        Printed(0,text);
    }
    void Begin(bool active) {
        playing=active;
        Check(!vm.Run("prefix='posted'; result=''","@fixture"));
    }
    void Post(Trial t) {
        auto send=[&] {
            IClientEvents& cb=t.UseBase()?static_cast<IClientEvents&>(base):events;
            CNullClient client(manager,t.Name().c_str(),t.Index(),t.Id(),{},0);
            auto data=t.Bytes();
            gpg::MemBuffer<const char> buffer{{},data.data(),data.data()+data.size()};
            cb.OnDisconnected(client);
            cb.OnEjectRequest(client,client);
            cb.OnPayload(client,buffer);
            cb.OnGameSpeed(client,t.Speed());
            cb.OnWait({});
            cb.OnResume();
        };
        if (t.Worker()) std::thread(send).join();
        else send();
    }
    void Drain(bool active) {
        playing=active;
        Check(!vm.Run("prefix='drained'","@fixture"));
        while (SleepEx(0,TRUE)==WAIT_IO_COMPLETION) {}
    }
    std::string Result() {
        auto* L=vm.Get();
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
};
} // namespace wldclient

int main(int argc,char** argv) { return wldclient::Run<wldclient::Native>(argc,argv); }
