#include "rebuilders_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"

namespace rebuilders {
using namespace Moho;
struct Rules final : RRuleGameRules {
    mutable U calls=0;
    int next=0;
    RBlueprint* blueprints[2]{};
    EntityCategory category;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"REBUILDER"));
        ++calls;
        return category;
    }
    RBlueprint* AtOrdinal(int i) const override { Check(unsigned(i)<2);return blueprints[i]; }
};
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Builder final : CAiBuilderImpl {
    RUnitBlueprint* expected=nullptr;
    Result result;
    void SetSite(SOCellPos pos,const RUnitBlueprint* bp) override {
        Check(bp==expected);
        result.Record(std::uint16_t(pos.x)|(U(std::uint16_t(pos.z))<<16));
    }
};
struct Native {
    Sim sim;
    Army army;
    Rules rules;
    RUnitBlueprint bp{"target",&rules},other{"other",&rules};
    Builder builders[actors];
    CUnitCommand commands[actors][orders];
    CUnitCommandQueue queues[actors];
    Unit source,units[actors];
    Native() {
        sim.mRules=&rules;
        source.mSim=&sim;
        source.mArmy=&army;
        source.mConstant.mBlueprint=&bp;
        bp.mBlueprintOrdinal=0;other.mBlueprintOrdinal=1;
        rules.blueprints[0]=&bp;rules.blueprints[1]=&other;
        army.mFirstUnitOrdinal=0;army.mLastUnitOrdinal=1;
        army.mUnitSets.resize(2);
        for (U j=0;j<actors;++j) {
            auto& actor=units[j];
            actor.mConstant.mEntity.value=100+j;
            actor.mCommandQueue=&queues[j];
            builders[j].expected=&bp;
            Check(army.mUnitSets[j/4].Insert(&actor).second);
        }
    }
    ~Native() {
        for (auto& u:units) { u.mBuilder=nullptr;u.mCommandQueue=nullptr; }
    }
    void Run(const Sample& s) {
        rules.calls=0;
        rules.category=EntityCategory{};
        rules.category.mHelper.mRules=&rules;
        for (U i=0;i<2;++i) if (s.groups&(1u<<i)) rules.category.mSet.Add(i);
        bp.mFootprint={s.sx,s.sz,0,0,0,0,0};
        bp.mAltFootprint={s.sz,s.sx,0,0,0,0,0};
        source.mVariable.mUnknown117=s.alternate;
        source.mVariable.mTransform28.position=s.position;
        for (U j=0;j<actors;++j) {
            const auto& a=s.data[j];
            auto& unit=units[j];
            unit.mVariable.mUnknown114=a.building;
            unit.mVariable.mUnknown115=a.dead;
            unit.mUnknown1A1=a.destroyed;
            unit.mBuilder=a.builder ? &builders[j]:nullptr;
            builders[j].result={};
            for (U i=0;i<a.length;++i) {
                auto k=a.kind[i];
                auto& c=commands[j][i];
                c.mVariable.mType=k==WrongOrder ? UNITCOMMAND_Repair:UNITCOMMAND_Guard;
                c.mConstant.mBlueprint=k==WrongBlueprint ? &other:&bp;
                c.mTarget=SCommandTarget(s.Target(k));
                queues[j].mCommands.emplace_back(k==Expired ? nullptr:&c);
            }
        }
        source.NotifyRebuilders();
        Emit(rules.calls);
        for (U j=0;j<actors;++j) {
            builders[j].result.Show();
            auto& links=queues[j].mCommands;
            for (U i=0;i<links.size();++i) {
                auto& link=links[i];
                Check(commands[j][i].mWeakHead==(link.Get() ? &link:nullptr) && !link.mNext);
            }
            links.clear();
        }
    }
};
} // namespace rebuilders
int main(int argc,char** argv) { return rebuilders::Cases<rebuilders::Native>(argc,argv); }
