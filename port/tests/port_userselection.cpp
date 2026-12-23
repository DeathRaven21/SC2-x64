#include "rule_entities.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/UserOrder.h"
#include "../src/moho/UserOrderLua.h"
#include "userselection_fixture.h"

namespace userselection {
using namespace Moho;
struct Native : Listener<const UserSelectionChange&> {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { Wire(m.Data(),m.Size()); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db;
    ScriptState ui;
    UserUnit units[3];
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    SSTIArmyVariableData army;
    LuaInitGroups groups;
    UserOrderLuaBindings bindings{groups,orders};
    void OnEvent(const UserSelectionChange& e) override {
        Show(e.previous.size());Show(e.current.size());Show(e.added.size());Show(e.removed.size());
    }
    Native(RRuleGameRules* rules,const Plan& p) : db(p.index%17) {
        orders.rules=rules;
        view.army=p.observer?~0u:0;
        view.lua=ui.Get();
        view.session=&driver;
        driver.mBeat=p.index+1;
        driver.mPendingSince=1;
        orders.armies.push_back(&army);
        orders.selectionChanged.Subscribe(*this);
        orders.allowEndMode=[allow=p.index%3!=0](bool end) { Show(end);return allow; };
        orders.endCommandMode=[] { Show(0xe0); };
        orders.onIssued=[](const auto& members,const auto&,bool) {
            Show(0xc01);
            for (auto* member:members) Show(member->mId.value);
        };
        auto* L=ui.Get();
        groups.user.Apply(L);
        for (auto* name:{"SessionIsActive","DebugFacilitiesEnabled"}) {
            lua_getglobal(L,name);
            UserOrderLuaBindings::RegisterMenu(L);
            lua_getglobal(L,name);
            Verify(lua_isfunction(L,-1) && lua_rawequal(L,-1,-2));
            lua_pop(L,2);
        }
        Verify(!ui.Run(script,"@ui"));
        for (U j=0;j<3;++j) {
            auto& unit=units[j];
            unit.mId={12+j};
            unit.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(j==2?p.kind:j));
            unit.InitializeQueues(db,*rules);
            orders.entities[unit.mId.value]=&unit;
            lua_getglobal(L,j==0?"a":j==1?"b":"c");
            Verify(unit.Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        }
        {
            UserUnit expired;
            lua_getglobal(L,"expired");
            Verify(expired.Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        }
        auto ref=units[0].GetDerivedObjectRef();
        auto* type=units[0].GetClass();
        Verify(type && ref.mObj==units && ref.mType==type);
        Verify(type->mSize==sizeof(UserUnit) && !std::strcmp(type->GetName(),"UserUnit"));
        Verify(type->mBases.size()==2);
        auto* bytes=reinterpret_cast<char*>(units);
        Verify(bytes+type->mBases[0].mOffset==reinterpret_cast<char*>(static_cast<CScriptObject*>(units)));
        Verify(bytes+type->mBases[1].mOffset==reinterpret_cast<char*>(static_cast<IUnit*>(units)));
        units[2].mAttachedTo={p.parent};
        units[2].mDead=p.dead;
        units[2].mUnitVariable.mFlags68[2]=p.carried;
        units[2].mUnitVariable.mMovement=ERuleBPUnitMovementType(p.movement);
        units[2].mUnitVariable.mUnknown20=p.disabled?(1LL<<34):0;
    }
    void Active(bool yes) { view.session=yes?&driver:nullptr; }
    void Refresh(U i) {
        units[0].mDead=i&1;
        units[1].mUnitVariable.mUnknown20=(i&2)?(1LL<<34):0;
        units[0].mFlag15E=i&4;
        if (i&8) ++orders.selectionCount;
        orders.RefreshSelection();
    }
    void Submit(const char* expr) {
        auto* L=ui.Get();
        if (ui.Run(expr,"@orders")) { std::fprintf(stderr,"%s: %s\n",expr,lua_tostring(L,-1));std::abort(); }
        lua_getglobal(L,"result");
        std::printf("%s ",lua_tostring(L,-1));
        lua_pop(L,1);
        Show(orders.selectionCount);
        for (U j=0;j<3;++j) {
            Show(driver.mSelection.Contains(12+j));
            Show(units[j].mQueue->Commands().size());
        }
    }
};
} // namespace userselection

int main(int argc,char** argv) {
    {
        Moho::ScriptState menu;
        Moho::UserOrderLuaBindings::RegisterMenu(menu.Get());
        if (menu.Run("assert(SessionIsActive()==false and DebugFacilitiesEnabled()==false "
                     "and GetSelectedUnits==nil)","@menu") || lua_gettop(menu.Get())) return 1;
    }
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(userselection::records);
    catalog.Publish();
    userselection::Run<userselection::Native>(catalog.rules.get(),argc>1?std::atoi(argv[1]):64);
}
