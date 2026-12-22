#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/UnitEnums.h"
#include "uiunit_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uiunit {
using namespace Moho;
struct Native final : CClientManagerImpl {
    ScriptState ui;
    CMarshaller send{*this};
    CSimDriver driver{send};
    UserCommandDB db{0};
    UserUnit units[2];
    UserEntity other;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } widget;
    UserWorldInput input{world,services,widget};
    SSTIArmyVariableData army,enemy;
    Console registry;
    UIConsole console{registry,view};
    void Broadcast(const CMessage& m) override { Packet(m.Data(),m.Size()); }
    explicit Native(const Plan& p) : CClientManagerImpl(0,0,false) {
        if (!p.i) for (auto cmd:commands) {
            auto* c=registry.Find(cmd.name);
            Check(c && Console::Get().Find(cmd.name));
            std::printf(" %s %s\n",c->Name(),c->Help());
        }
        Check(!ui.Run(setup,"@ui"));
        view.lua=ui.Get();
        view.session=p.Active()?&driver:nullptr;
        driver.mPendingSince=1;
        driver.mBeat=1+p.i;
        input.selection.debugAllowed=p.Debug();
        input.selection.allowFocusChange=true;
        console.state=p.State();
        orders.armies={&army,&enemy};
        for (U j=0;j<p.Count();++j) {
            auto& u=units[j];
            u.mId={12+j+p.i};
            u.mUnitVariable.mUnknown78[0]=p.Name();
            view.selected.try_emplace(j,p.Other() && !j?&other:static_cast<UserEntity*>(&u));
        }
        if (!p.i) {
            Check(!ui.Run("function import() error('rename') end","@ui"));
            Execute("UI_ShowRenameDialog");
            Check(!ui.Run(setup,"@ui"));
        }
        if (p.i%5==2) {
            UserEntity expired;
            view.selected.try_emplace(3,&expired);
        }
    }
    int Focus() const { return driver.mFocusArmy; }
    void Execute(const char* command) { registry.Execute(command); Check(!lua_gettop(view.lua)); }
    void End() {
        lua_getglobal(view.lua,"result");
        std::printf(" <%s>",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
    }
};
struct Handler final : IConOutputHandler { void Output(const char* s) override { Message(s); } };
} // namespace uiunit
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    uiunit::Handler handler;
    Moho::AddConsoleOutputHandler(handler);
    return uiunit::Run<uiunit::Native>(argc>1?std::atoi(argv[1]):512);
}
