#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/UserOrderConsole.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/UnitEnums.h"
#include "orderconsole_fixture.h"
extern "C" {
#include <lua.h>
}

namespace orderconsole {
using namespace Moho;
struct Native final : CClientManagerImpl,Listener<const UserSelectionChange&> {
    ScriptState ui;
    CMarshaller send{*this};
    CSimDriver driver{send};
    UserCommandDB db{0};
    UserUnit units[3];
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
    SSTIArmyVariableData army,enemy;
    Console registry;
    UserOrderConsole console{registry,view};
    UIConsole hud{registry,view};
    void Broadcast(const CMessage& m) override { Packet(m.Data(),m.Size()); }
    void OnEvent(const UserSelectionChange& e) override {
        std::printf(" %u%u%u%u",U(e.previous.size()),U(e.current.size()),U(e.added.size()),U(e.removed.size()));
    }
    explicit Native(const Plan& p) : CClientManagerImpl(0,0,false) {
        if (!p.i) for (auto cmd:commands) {
            auto* c=registry.Find(cmd.name);
            Check(c && Console::Get().Find(cmd.name));
            std::printf(" %s %s\n",c->Name(),c->Help());
        }
        Check(!ui.Run(setup,"@ui"));
        view.lua=ui.Get();
        view.army=p.Army();
        view.session=p.Active()?&driver:nullptr;
        driver.mPendingSince=1;
        driver.mBeat=1+p.i;
        Fill(heights.Data());
        terrain.SetWater(p.Water(),8);
        services.map=&terrain;
        float pos[3];
        p.Position(pos);
        view.cursor={pos[0],pos[1],pos[2]};
        orders.armies={&army,&enemy};
        orders.selectionChanged.Subscribe(*this);
        orders.onIssued=[](const auto& members,const auto&,bool) {
            std::printf(" O");
            for (auto* member:members) std::printf("%u",member->mId.value);
        };
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mId={12+j};
            u.mLayer=ELayer(p.Layer(j));
            u.mUnitVariable.mAttributes.mValues[1]=p.Offset(j);
            u.mUnitVariable.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(p.Caps(j));
            u.mQueue=std::make_unique<UserCommandQueue>(u,db);
            if ((p.Mask()>>j)&1) view.selected.try_emplace(j,&u);
        }
    }
    void Execute(const char* command) { registry.Execute(command); Check(!lua_gettop(view.lua)); }
    void SetOwners(const Plan& p) { for (U j=0;j<3;++j) units[j].mId={p.Id(j)}; }
    void End() {
        lua_getglobal(view.lua,"result");
        std::printf(" <%s> %u",lua_tostring(view.lua,-1),orders.selectionCount);
        lua_pop(view.lua,1);
        for (auto& u:units) std::printf(" %u",U(u.mQueue->Commands().size()));
    }
};
struct Handler final : IConOutputHandler { void Output(const char* s) override { Message(s); } };
} // namespace orderconsole
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    orderconsole::Handler handler;
    Moho::AddConsoleOutputHandler(handler);
    return orderconsole::Run<orderconsole::Native>(argc>1?std::atoi(argv[1]):512);
}
