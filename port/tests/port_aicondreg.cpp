#include "ai_brain_lua.h"
#include "aicondreg_fixture.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiSkirmishConditions.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace aicondreg {
using namespace aibrain64;
struct Native {
    Case& t;
    Catalog catalog;
    RUnitBlueprint a{"a",&catalog},b{"b",&catalog};
    AiConstructionUtility templates;
    CAiBrain brain;
    Unit unit;
    RAiSkirmishItemBlueprint plain{"plain",&catalog};
    RAiSkirmishEngineerBlueprint first{"first",&catalog},second{"second",&catalog};
    AiSkirmishConditions task;
    explicit Native(Case& c) : t(c) {
        task.mBrain=&brain;
        a.mFootprint.mSizeX=a.mFootprint.mSizeZ=2;
        b.mFootprint.mSizeX=t.SizeX();
        b.mFootprint.mSizeZ=t.SizeZ();
        templates.mTemplates["original"]=&a;
        templates.mTemplates["second-unit-template"]=&b;
        for (auto* bp:{&first,&second}) {
            bool next=bp==&second;
            auto I=[&](U id) { return t.I(id,next); };
            bp->mUnitToBuild=t.Template(next);
            bp->mSkirmishResourceType=ESkirmishResourceType(I(9));
            bp->mPlatoonBehavior=ESkirmishPlatoonTaskType(I(10));
            bp->mBuildLocation=ESkirmishBuildLocationType(I(11));
            bp->mBuildRelative=ESkirmishBuildRelativeType(I(12));
            bp->mThreatCheckType=ESkirmishThreatCheckType(I(13));
            bp->mNumJumps=I(14);bp->mJumpSize=I(15);bp->mBufferSize=I(16);
            bp->mThreatType=EThreatType(I(17));bp->mNumThreatRings=I(18);
            bp->mThreatMinimum=I(19);bp->mThreatMaximum=I(20);
            bp->mCategoryCheck=t.Text(21,next);
            bp->mCategoryCheckRadius=float(I(22));
            bp->mCategoryCheckMinimum=I(23);bp->mCategoryCheckMaximum=I(24);
            bp->mAlliance=EAlliance(I(25));
            bp->mUnitIdsMaximumCount=I(26);bp->mUnitIdsMinimumCount=I(27);
            bp->mUnitIds={t.Text(28,next),t.Text(29,next)};
            if (I(30)) bp->mUnitIds.pop_back();
            bp->mUnitBuildDistanceMaximum=float(I(31));
            bp->mStartupItem=I(32);
        }
        auto value=std::make_unique<AiSkirmishConditionStatus>();
        Check(int(value->mSpec.mConditionType)==68 && value->mBase.empty());
        if (t.Change()==30) {
            value->mItem=&second;
            value->mType=value->mSpec.mConditionType=SKIRMISHCONDITION_EngineerBlueprintPositionQuery;
            Check(!value->Matches("",value->mSpec,first,templates));
        }
    }
    U Insert(bool next,bool direct) {
        RAiSkirmishCondition rule;
        rule.mConditionType=ESkirmishConditionType(t.Type(next));
        rule.mConditionBool=t.I(33,next);
        rule.mConditionFloat=float(t.I(34,next));
        rule.mConditionIntegerOne=t.I(35,next);
        rule.mConditionIntegerTwo=t.I(36,next);
        rule.mConditionCategoryStringOne=t.Text(37,next);
        rule.mConditionCategoryStringTwo=t.Text(38,next);
        rule.mConditionStringOne=t.Text(39,next);
        rule.mConditionStringTwo=t.Text(40,next);
        rule.mConditionCategoryOne.mSet.Add(411+t.I(41,next));
        auto* item=t.Engineer(next) ? (next ? &second:&first):&plain;
        auto evaluate=[this](CAiBrain& b,Unit* u) {
            Check(&b==&brain && (!u || u==&unit));
            return t.Eval(u!=nullptr);
        };
        return direct ? task.Add(rule,*item,evaluate):task.Register(t.Base(next),rule,*item,templates,evaluate);
    }
    U Count() const { return unsigned(task.mEntries.size()); }
    bool Status(U i,bool withUnit) { return task.Status(i,withUnit ? &unit:nullptr); }
    void Indices() {
        for (const auto& e:task.mEntries) {
            auto& c=e->mSpec;
            std::printf("[%d:%s:%s:%d]",int(e->mType),e->mBase.c_str(),c.mConditionStringTwo.c_str(),
                        int(c.mConditionCategoryOne.mSet.Contains(411)));
        }
        std::printf(" c");
        for (auto id:task.mCached) std::printf("%u",id);
        std::printf(" q");
        for (auto id:task.mQueries) std::printf("%u",id);
    }
};
} // namespace aicondreg

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aicondreg::Cases<aicondreg::Native>(argc,argv);
}
