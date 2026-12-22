#include "../src/moho/UnitPlacementLua.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/STIMap.h"
#include "unitatmouse_fixture.h"
extern "C" {
#include <lua.h>
}

namespace unitatmouse {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller sink{manager};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    ScriptState ui;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    struct Rules : RRuleGameRules {
        RUnitBlueprint unit{"test",this};
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
        RUnitBlueprint* FindUnit(const RResId& id) override {
            Lookup(id.mName.c_str());
            return &unit;
        }
    } rules;
    STIMap map{64,64};
    LuaInitGroups groups;
    UnitPlacementLua binding{groups,orders,map};
    Native() {
        driver.mPendingSince=1;
        orders.rules=&rules;
        view.lua=ui.Get();
        auto* f=groups.user.First();
        std::printf("%s %s %s\n",f->Name(),f->Category(),f->Help());
        groups.user.Apply(view.lua);
    }
    void Test(const Plan& p) {
        view.session=p.active?&driver:nullptr;
        view.cursor={p.cursor[0],p.cursor[1],p.cursor[2]};
        rules.unit.mBlueprintId=p.name;
        rules.unit.mPhysics.mMotionType=p.mobile?RULEUMT_Land:RULEUMT_None;
        rules.unit.mFootprint={p.x,p.z,0,0,0,0,0};
        Check(!ui.Run(p.script,"@fixture") && !lua_gettop(view.lua));
    }
};
} // namespace unitatmouse
int main(int argc,char** argv) {
    return unitatmouse::Run<unitatmouse::Native>(argc,argv);
}
