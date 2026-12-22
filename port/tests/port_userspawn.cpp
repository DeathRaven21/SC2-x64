#include "../src/moho/CameraList.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SharedRandom.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserResearch.h"
#include "../src/moho/UserSpawnConsole.h"
#include "../src/moho/UserWorldInput.h"
#include "userspawn_fixture.h"
extern "C" {
#include <lua.h>
}

namespace userspawn {
using namespace Moho;
struct Native final : IConOutputHandler,CClientManagerImpl,RRuleGameRules {
    ScriptState vm;
    CameraList cameras;
    Console registry;
    CMarshaller send{*this};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } widget;
    UserWorldInput input{world,services,widget};
    HeightMap heights{width,height};
    STIMap terrain{heights};
    UserArmyContext player{0};
    UserArmy first,second;
    SharedRandom random{123,456};
    UserSpawnConsole commands{registry,view,cameras,&random};
    RUnitBlueprint unit{"TestName",this};
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RUnitBlueprint* FindUnit(const RResId& id) override { return Lookup(id.mName.c_str()) ? &unit : nullptr; }
    void Broadcast(const CMessage& m) override { Packet(m.Data(),m.Size()); }
    void Output(const char* s) override { Message(s); }
    Native() : CClientManagerImpl(0,0,false) {
        Check(!vm.Run(setup,"@fixture"));
        view.lua=vm.Get();
        commands.pick=[](float x,float y) {
            float p[3]; Pick(p,x,y);
            return gpg::Vector3{p[0],p[1],p[2]};
        };
        commands.onUnknownUnit=[] { std::printf(" !"); };
        Fill(heights.Data());
        services.map=&terrain;
        orders.rules=this;
        orders.player=&player;
        player.armies={&first,nullptr,&second};
        first.mConstant.mIndex=9;
        second.mConstant.mIndex=4;
        driver.mPendingSince=1;
        for (auto* name:names) {
            auto* c=registry.Find(name);
            Check(c && Console::Get().Find(name));
            std::printf("%s %s\n",c->Name(),c->Help());
        }
        AddConsoleOutputHandler(*this);
    }
    void Begin(bool active,U army,bool water,int sx,int sz,float x,float y,float z) {
        view.session=active?&driver:nullptr;
        view.army=army;
        terrain.SetWater(water,8.f);
        unit.mFootprint={std::uint8_t(sx),std::uint8_t(sz),1,0,0,0,0};
        view.cursor={x,y,z};
    }
    void Execute(const char* cmd) {
        registry.Execute(cmd);
        Check(!lua_gettop(view.lua));
    }
    U Next() { return random.Next(); }
};
} // namespace userspawn
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return userspawn::Run<userspawn::Native>(argc>1?std::atoi(argv[1]):512);
}
