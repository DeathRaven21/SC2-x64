#include "rule_entities.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ArmyVariableData.h"
#include "userlua_fixture.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/UserOrderLua.h"

namespace userlua {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        bool quiet=false;
        void Broadcast(const CMessage& m) override { if (!quiet) Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db;
    UserUnit units[3];
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    SSTIArmyVariableData army;
    LuaInitGroups groups;
    UserOrderLuaBindings bindings{groups,orders};
    ScriptState ui;
    std::shared_ptr<bool> flag=std::make_shared<bool>();
    Native(RRuleGameRules* rules,U i) : db(i%17) {
        orders.rules=rules;
        view.army=i%7==3?~0u:0;
        view.lua=ui.Get();
        view.session=&driver;
        driver.mBeat=i+1;
        driver.mPendingSince=1;
        orders.armies.push_back(&army);
        orders.refresh=flag;
        orders.onIssued=[](const auto& members,const auto&,bool) {
            Show(0xc01);
            for (auto* member:members) Show(member->mId.value);
        };
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.mId={12+j};
            unit.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(j%2));
            unit.mDead=j==2 && i%2;
            unit.InitializeQueues(db,*rules);
            orders.entities[unit.mId.value]=&unit;
            if (i%5!=j+1) view.selected.try_emplace(j,&unit);
        }
        groups.user.Apply(ui.Get());
    }
    void Submit(const char* script) {
        *flag=false;
        Verify(!ui.Run(script,"@ui"));
        Show(*flag);Show(db.mCommands.size());
        for (auto& unit:units) {
            auto& q=*unit.mQueue;
            Show(q.Commands().size());
            Show(q.Last()?unsigned(q.Last()->mConstant.mId):~0u);
        }
    }
};
} // namespace userlua

int main(int argc,char** argv) {
    Moho::UNITCOMMAND_RegisterEnums();
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(userlua::records);
    catalog.Publish();
    // Omitted optional payloads have no Lua slot. Compare explicit nil in
    // both binaries and additionally verify omission in the native client.
    {
        userlua::Native client(catalog.rules.get(),0);
        client.manager.quiet=true;
        client.orders.onIssued={};
        userlua::Verify(!client.ui.Run("IssueCommand('Stop')","@ui"));
        auto* order=client.db.Find(0);
        userlua::Verify(order && order->Type()==Moho::UNITCOMMAND_Stop && order->Contains(client.units[0]));
    }
    userlua::Run<userlua::Native>(catalog.rules.get(),argc>1?std::atoi(argv[1]):64);
}
