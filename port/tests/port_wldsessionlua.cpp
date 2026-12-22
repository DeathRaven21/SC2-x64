#include "WldSessionLua.h"
#include "SessionLaunch.h"
#include "ScriptState.h"
#include "wldsessionlua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace wldsessionlua {
using namespace Moho;
struct Slot final : CClientBase {
    Case q;
    Slot(CClientManagerImpl& owner,U index,Case plan)
        : CClientBase(owner,plan.Name(index).c_str(),index,plan.Id(index),{},index),q(plan) {
        for (U k=0;k<2;++k)
            for (U bit=0;bit<32;++bit)
                if (q.Word(index,k)&(1u<<bit)) mValidCommandSources.Add(k*32+bit);
    }
    bool Active() const override { return q.Active(mIndex); }
    float Latency() const override { return q.Latency(mIndex); }
    float LastReceiveAge() const override { return q.Quiet(mIndex); }
    void Send(const CMessage&) override { std::abort(); }
    void SendPayload(const void* data,U n) override { wldsessionlua::Send(mIndex,data,n); }
    void Eject() override { wldsessionlua::Eject(mIndex); }
    void Dump() const override { std::abort(); }
    INetConnection* Connection() const override { return nullptr; }
};
struct Manager final : CClientManagerImpl {
    explicit Manager(Case q) : CClientManagerImpl(q.Count(),q.Speed(),true) {
        for (U i=0;i<q.Count();++i) mClients[i]=std::make_unique<Slot>(*this,i,q);
        mLocal=Client(q.Local());
        for (U i=0;i<q.Count();++i)
            for (U j=0;j<q.Requesters(i);++j)
                Client(i)->mEjectRequests.push_back({Client(q.Sender(i,j)),0});
    }
    int GameSpeed() const override { return mGameSpeed; }
    void RequestGameSpeed(int n) override { Speed(n); }
};
struct Native {
    ScriptState vm;
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    WldSessionLua host{phase,queue};
    LuaInitGroups groups;
    WldSessionBindings bindings{groups,host};
    void Execute(const std::string& script) {
        if (!vm.Run(script,"@fixture") && !lua_gettop(vm.Get())) return;
        std::fprintf(stderr,"%s\n",lua_tostring(vm.Get(),-1));
        std::abort();
    }
    void Result() {
        lua_getglobal(vm.Get(),"result");
        std::printf("%s\n",lua_tostring(vm.Get(),-1));
        lua_pop(vm.Get(),1);
    }
    Native() {
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
        Execute("result=type(GetSessionClients())");
        Result();
    }
    void Test(Case q) {
        Manager clients(q);
        host.current=[&]{return WldSessionLua::View{&clients,q.Present(),q.Replay(),q.Army(),q.Restricted()};};
        phase.phase=int(q.Phase());
        if (q.i==1) host.Register(vm.Get());
        Execute(q.Script());
        if (q.Launch()) {
            auto launch=queue.Take();
            Check(launch!=nullptr);
            Launch(unsigned(phase.phase),launch->mName.c_str(),U(launch->mInfo->mArmies.size()));
        }
        Result();
        host.current={};
    }
};
} // namespace wldsessionlua
int main(int argc,char** argv) { return wldsessionlua::Run<wldsessionlua::Native>(argc,argv); }
