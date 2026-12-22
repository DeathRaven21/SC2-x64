#include "../src/moho/UIRollover.h"
#include "../src/moho/UserWorldView.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/StatValues.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/ScriptState.h"
#include "uirollover_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uirollover {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    struct Rules : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 7; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    ScriptState vm;
    std::unique_ptr<RUnitBlueprint> blueprints[4];
    UserArmy armies[3];
    UserUnit units[3];
    UserEntity* prop=nullptr;
    std::unique_ptr<UserFrameReceiver> frames;
    WorldCursor cursor;
    LuaInitGroups groups;
    UIRolloverBindings bindings{groups,orders,cursor};
    struct Tree final : Stats<StatItem> {};
    Native() {
        orders.rules=&rules;
        auto* L=vm.Get();
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(L);
        Check(!vm.Run(setup,"@fixture"));
        for (U k=0;k<4;++k) {
            blueprints[k]=std::make_unique<RUnitBlueprint>(bpNames[k],&rules);
            if (k==3) break;
            units[k].mUnitConstant.mStats=std::make_shared<Tree>();
            armies[k].mConstant.mIndex=11+k;
            lua_getglobal(L,objectNames[k]);
            Check(units[k].CScriptObject::Attach(LuaObject(L,-1)));
            lua_settop(L,0);
        }
        frames=std::make_unique<UserFrameReceiver>(orders,32,32);
        SimFrame frame;
        frame.mNewEntities.emplace_back().mEntity={propId};
        auto& update=frame.mUpdates.mEntities.emplace_back();
        update.mId={propId};
        update.mData.mUnknown64=.375f;
        frames->Apply(frame);
        frames->Player().armies={armies,armies+1,armies+2};
        prop=orders.entities.at(propId);
        orders.entities.emplace(buildId,units+1);
        orders.entities.emplace(guardId,units+2);
    }
    std::string Run(Trial t) {
        if (t.i==1) bindings.Register(vm.Get());
        prop->mBlueprint=t.HasBP(3)?blueprints[3].get():nullptr;
        for (U k=0;k<3;++k) {
            auto& unit=units[k];
            blueprints[k]->mPhysics.mMotionType=ERuleBPUnitMovementType(t.Motion(k));
            unit.mBlueprint=t.HasBP(k)?blueprints[k].get():nullptr;
            unit.mId={t.Id(k)};
            unit.mFlags698=t.Flags(k);
            unit.mHealth=t.Value(k,0);
            unit.mMaxHealth=t.Value(k,1);
            armies[k].mVariable.mPlayerColor=t.Color(k);
            auto& data=unit.mUnitVariable;
            data.mUnknown20=t.Upgrade()?64:0;
            for (U n=0;n<4;++n) data.mUnknown2C[n]=t.Value(k,n+2);
            for (U n=0;n<9;++n) {
                data.mUnknown3C[n/3][n%3]=t.Count(k,n);
                data.mEconomy[n/3][n%3]=t.Value(k,n+6);
            }
            for (U n=0;n<3;++n) data.mUnknownD4[n]={t.TargetId(n)};
            data.mUnknown78[0]=t.Name(k);
            auto* kills=unit.GetStat("KILLS");
            kills->mType.store(STAT_TYPE_INT);
            SetStatValue(*kills,t.Count(k,10));
        }
        cursor.valid=t.Valid();
        cursor.target.Set(t.Target()==3?prop:t.Target()==4?nullptr:units);
        auto* L=vm.Get();
        Check(!vm.Run(script,"@fixture") && !lua_gettop(L));
        lua_getglobal(L,"result");
        std::string text=lua_tostring(L,-1);
        lua_pop(L,1);
        return text;
    }
};
} // namespace uirollover
int main(int argc,char** argv) { return uirollover::Cases<uirollover::Native>(argc,argv); }
