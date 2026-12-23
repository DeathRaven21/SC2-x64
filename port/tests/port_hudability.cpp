#include "hudability_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/HudAbilityOrder.h"
#include "../src/moho/HudCommandAction.h"
#include "../src/moho/HudCommandScene.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/HudAbilityCommand.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UserOrder.h"
extern "C" {
#include <lua.h>
}

namespace hudability {
using namespace Moho;
struct Native {
    struct Rules : RRuleGameRules {
        RAbilityBlueprint* ability=nullptr;
        RAbilityBlueprint* FindAbility(const RResId& id) override {
            if (ability) std::printf("lookup[%s] ",id.mName.c_str());
            return ability;
        }
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        bool ResolveName(std::string&) override { std::abort(); }
    } rules;
    ScriptState uiState;
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db;
    UserUnit units[2];
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    SSTIArmyVariableData army;
    gpg::Rect2i area{0,0,256,256};
    explicit Native(Trial t) : db(t.Source()) {
        view.lua=uiState.Get();
        view.army=0;
        driver.mBeat=t.i+1;
        driver.mPendingSince=1;
        orders.playable=&area;
        orders.armies.push_back(&army);
        if (uiState.Run(script,"@fixture")) std::abort();
        for (U i=0;i<t.Selection();++i) {
            units[i].mId={12+i};
            view.selected.try_emplace(12+i,&units[i]);
        }
        orders.onIssued=[](const auto& members,const auto&,bool) {
            Show(0xc01);
            for (auto* member:members) Show(member->mId.value);
        };
    }
    void Lookup(Trial t) {
        std::unique_ptr<RAbilityBlueprint> bp[5];
        auto& u=units[0];
        auto& entries=u.mUnitVariable.mAbilities;
        entries.resize(t.AbilityCount());
        for (U i=0;i<t.AbilityCount();++i) {
            bp[i]=std::make_unique<RAbilityBlueprint>("test",&rules);
            bp[i]->mBlueprintId=t.Blueprint(i);
            entries[i].mBlueprint=bp[i].get();
        }
        auto index=[&](auto* p) { Show(p ? U(p-entries.begin()) : ~0u); };
        for (int i:{-1,0,1,2,3,4,5,0x7fffffff}) index(u.GetAbility(i));
        index(u.FindAbility(t.Lookup()));
        entries.clear();
    }
    void Test(Trial t) {
        RAbilityBlueprint bp("base_identifier",&rules);
        bp.mResourceId.mName=t.Id();
        bp.mCommandType=EAbilityCommandType(t.Type());
        if (t.Button()) {
            if (!ui::CommandXtra(orders,t.Primary()?1:2,&bp,{},{})) std::abort();
        } else ui::ActivateAbility(orders,bp);
        Result();
    }
    void Order(Trial t) {
        if (uiState.Run(t.Setup().c_str(),"@fixture")) std::abort();
        if (t.Button()) {
            if (!ui::CommandXtra(orders,t.Primary()?1:2,nullptr,t.Action(),t.Behavior())) std::abort();
        } else ui::ActivateOrder(orders,t.Action(),t.Behavior());
        Result();
    }
    void Controller(Trial t) {
        if (uiState.Run(t.ControllerTable().c_str(),"@controller")) std::abort();
        ui::HudCommandHost host;
        ui::HudCommandScene layout(host);
        auto* L=uiState.Get();
        lua_getglobal(L,"UIOrdersTable");
        layout.orders=LuaObject(L,-1);
        lua_pop(L,1);
        RAbilityBlueprint bp("controller_base_id",&rules);
        bp.mResourceId.mName=t.Id();
        bp.mCommandType=EAbilityCommandType(t.Type());
        rules.ability=&bp;
        orders.rules=&rules;
        layout.activeAbility="previous";
        layout.hovered=0x10;
        std::function<void()> response;
        {
            ui::HudCommandAction action(layout,orders);
            action.localize=Caption;
            action.dialog=[&](const DialogRequest& r) {
                if (!r.pause || r.waiting || r.tutorial || r.labels[2] || !r.callbacks[0] ||
                    r.callbacks[1] || r.callbacks[2] || response) std::abort();
                Dialog(r.text,r.labels[0],r.labels[1]);
                response=r.callbacks[0];
            };
            action.Release(t.ControllerCommand(),t.KeyArgument());
            State(layout.hovered,layout.activeAbility.c_str());
            if (response && t.DoConfirm()) {
                layout.hovered=t.OnConfirm(layout.hovered);
                response();
            }
            if (t.CheckDirect()) {
                layout.hovered=t.ControllerCommand();
                action.Confirm();
            }
        }
        if (response) response(); // A closed command panel drops a late answer.
        rules.ability=nullptr;
        Result();
    }
    void Hotkey(Trial t) {
        if (uiState.Run("result='-'","@hotkey")) std::abort();
        Console console;
        orders.rules=&rules;
        {
            ui::HudAbilityCommand ability(console,t.Detached()?nullptr:&orders);
            auto* command=console.Find("UICommandSpecAbil");
            if (!command || std::string(command->Help())!=
                "UICommandSpecAbil - Called on key bound request to activate an ability.") std::abort();
            // The native command also rejects absent arguments and a missing definition.
            command->Execute({});
            command->Execute({command->Name()});
            command->Execute({command->Name(),"not_registered"});
            RAbilityBlueprint bp("base_identifier",&rules);
            bp.mResourceId.mName=t.Id();
            bp.mCommandType=EAbilityCommandType(t.Type());
            rules.ability=&bp;
            command->Execute({command->Name(),t.KeyArgument(),"trailing"});
            rules.ability=nullptr;
        }
        if (console.Find("UICommandSpecAbil")) std::abort();
        Result();
    }
    void FixedButton(Trial t) {
        if (uiState.Run("result='-'","@fixed")) std::abort();
        constexpr const char* actions[]={"CommandAttack","CommandStop","CommandPatrol",
                                         "CommandAssist","CommandMove"};
        if (!ui::CommandButton(orders,actions[t.Fixed()],int(t.Mouse()))) std::abort();
        Result();
    }
    void Result() {
        if (lua_gettop(view.lua)) std::abort();
        lua_getglobal(view.lua,"result");
        auto* text=lua_tostring(view.lua,-1);
        if (!text) std::abort();
        std::puts(text);
        lua_pop(view.lua,1);
    }
};
} // namespace hudability

int main(int argc,char** argv) {
    return hudability::RunTrials<hudability::Native>(argc,argv);
}
