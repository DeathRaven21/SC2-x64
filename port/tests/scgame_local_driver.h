#pragma once
#include "ClientManager.h"
#include "GameRules.h"
#include "UserFrame.h"
#include "scgamedisconnect_fixture.h"

namespace scgamedisconnect {
using namespace Moho;
struct LocalDriver : IMessageReceiver {
    struct Clients final : CClientManagerImpl {
        Clients():CClientManagerImpl(1,1,false) {}
        std::function<void()> beforeEject;
        void EjectOthers() override {
            if (beforeEject) beforeEject();
            scgamedisconnect::Eject();
        }
    } clients;
    CMarshaller sink{clients};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        void UpdateState(lua_State*) override { std::abort(); }
    } rules;
    UserArmy army;
    std::unique_ptr<UserFrameReceiver> world;
    U beat=0;
    LocalDriver() {
        clients.AddLocal("local",0,1,0);
        clients.Register(0,31,*this);
        orders.rules=&rules;
        world=std::make_unique<UserFrameReceiver>(orders,128,128);
    }
    void Receive(CMessage& message,CMessageDispatcher&) override {
        if (message.Type()==0x1d) Stop();
        if (message.Type()==6) Quit();
    }
    void Dispatch() {
        sink.Advance(1);
        clients.DispatchBeat(++beat);
    }
};
} // namespace scgamedisconnect
