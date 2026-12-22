#include "worldidle_native.h"
#include "UserFrame.h"
#include "UserUnitLua.h"
#include "unitlife_fixture.h"

namespace worldselect {
struct LifeTest : Input,Listener<UserUnit*> {
    using Input::Input;
    LuaInitGroups groups;
    UserUnitLuaBindings methods{groups};
    std::unique_ptr<UserFrameReceiver> receiver;
    void OnEvent(UserUnit* u) override {
        VerifyInput(!orders.entities.count(u->mId.value) && !receiver->FindUnit(u->mId));
        VerifyInput(u->mQueue && u->Table().State()==ui.Get());
        Show(u->mId.value);
        Show(u->mSelectionSets.size());
        Show(u->mUnitVariable.mUnknown74.value);
    }
    void Roster() {
        auto* army=receiver->Player().Army(0);
        auto quick=army->GetQuickSelect();
        Show(quick.size());
        for (const auto& entry:quick) Show(entry.Get() ? entry.Get()->mId.value : 0);
        Show(army->GetIdleEngineers().size());
        Show(army->GetIdleFactories().size());
        Show(army->GetIdleExperimentals().size());
    }
    void Run(Life f) {
        auto* L=ui.Get();
        groups.user.Apply(L);
        orders.armies.clear();
        orders.entities.clear();
        orders.allowEndMode=[](bool end) { Show(0xe00+U(end));return false; };
        receiver=std::make_unique<UserFrameReceiver>(orders,128,128);
        receiver->UnitRemoved().Subscribe(*this);
        SimFrame first;
        first.mBeat=10;
        first.mNewEntities.emplace_back().mEntity={15};
        first.mNewArmies.resize(1);
        first.mResearchDefinitions.resize(1);
        for (U j=0;j<3;++j) {
            auto& entry=first.mNewUnits.emplace_back();
            entry.mEntity.mEntity={12+j};
            entry.mEntity.mBlueprint=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(f.Category(j)));
            auto& data=entry.mUnit;
            data.mUnknown00=f.Flag(j,0);
            data.mUnknown0C=f.Flag(j,1);
            data.mUnknown1C=f.Flag(j,2);
            for (U k=0;k<3;++k) data.mValues[k]=f.Value(j,k);
        }
        receiver->Apply(first);
        for (U j=0;j<3;++j) {
            auto& u=*receiver->FindUnit({12+j});
            const auto& d=u.mUnitConstant;
            Show(d.mUnknown00);Show(d.mUnknown0C);Show(d.mUnknown1C);
            for (float v:d.mValues) floats::Print(v);
            Show(u.mIdleEngineerType);Show(u.mIdleFactoryType);Show(u.mIdleExperimentalType);
            Show(bool(u.mQueue));Show(bool(u.mAlternateQueue));Show(bool(u.mFactoryQueue));
            Show(u.mSelectionSets.size());
            VerifyInput(u.Table().Push());
            lua_setglobal(L,f.Name(j));
            if (f.Selected(j)) view.selected.try_emplace(j,&u);
        }
        Roster();
        VerifyInput(!ui.Run(initLife,"@init"));
        if (f.i&4) VerifyInput(!ui.Run("mutate=true","@mutate"));
        auto* old=receiver->FindUnit({12});
        old->mUnitVariable.mUnknown74={f.Next()};
        ScopedWeakPtr<UserEntity> link(old);
        SimFrame loss;
        loss.mBeat=11;
        loss.mHiddenEntities.push_back({12});
        receiver->Apply(loss);
        VerifyInput(!link.Get() && !receiver->FindUnit({12}));
        Roster();
        for (U id:{12,13,14}) Show(driver.mSelection.Contains(id));
        Show(orders.selectionCount);
        Show(view.selected.size());
        VerifyInput(!ui.Run(finalLife,"@final"));
        lua_getglobal(L,"result");
        std::printf("%s",lua_tostring(L,-1));
        lua_pop(L,1);
        VerifyInput(!ui.Run("assert(not pcall(a.GetSelectionSets,a))","@released"));
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
        worldselect::Lifetimes<worldselect::LifeTest>(rules,n);
    });
}
