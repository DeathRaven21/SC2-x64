#include "ai_brain_lua.h"
#include "skirmbase_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace skirmbase {
using namespace aibrain64;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Data : Catalog {
    EntityCategory extract;
    Data() {
        extract.mHelper.mRules=this;
        extract.mSet.Add(44);
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return extract;
    }
};
struct Native final : AiSkirmishBase {
    Data data;
    Sim sim;
    CAiBrain brain;
    RUnitBlueprint bp{"",&data};
    AiSkirmishItem item;
    Unit unit;
    void UnitIdle(Unit&) override { std::abort(); }
    Native() {
        Check(mState->mUnitCounts.empty() && mState->mMassPoints.empty() && mState->mName.empty());
        sim.mRules=&data;
        brain.mSim=&sim;
        mState->mBrain=&brain;
        unit.mConstant.mBlueprint=&bp;
        unit.mConstant.mEntity={128};
        unit.mSkirmishBase=this;
    }
    void Prepare(Trial trial) {
        auto& s=*mState;
        U i=trial.i;
        bp.mBlueprintOrdinal=(i&4) ? 45:44;
        bp.mBlueprintId=trial.Name();
        bp.mFootprint.mSizeX=(i/9)%6;
        bp.mFootprint.mSizeZ=(i/19)%7;
        unit.mVariable.mTransform28.position={trial.X(),-77,trial.Z()};
        unit.mSkirmishItem=i&8 ? nullptr:&item;
        item.mCount=i%3;
        s.mUnitCounts.emplace(trial.Key(),i%5);
        if (i&1) s.mEngineers->mUnits.Insert(&unit);
        if (i&2) s.mFactories->mUnits.Insert(&unit);
        s.mMassTarget=trial.Target();
        for (U j=0;j<trial.Num();++j) {
            auto& p=Points[j];
            s.mMassPoints.push_back({{p.x,p.z,p.x1,p.z1},EResourceType(p.type)});
        }
        s.mMassBuilt=trial.Mass();
        s.mMassAllied=(i/17)%3;
        s.mEngineerCount=i%4;
        s.mEngineers->mCount=i%6;
        s.mEngineerLimit=2;
        s.mNeedEngineer=i%9==5;
        SetEngineerLimit(trial.Limit());
    }
    void Remove() { RemoveEngineer(unit);RemoveFactory(unit); }
    void Destroy() { UnitDestroyed(unit); }
    void Dump() {
        auto& s=*mState;
        Value(s.mEngineers->IsEngineer(unit));Value(s.mFactories->IsFactory(unit));
        Value(s.mEngineers->Contains(unit));Value(s.mFactories->Contains(unit));
        Value(HasFreeMassPoint());Value(MeetsMassTarget());
        Value(Count(unit));
        Value(s.mMassBuilt);Value(s.mEngineerCount);Value(s.mEngineerLimit);Value(s.mNeedEngineer);
        Value(s.mEngineers->mCount);Value(item.mCount);
        Value(unit.mSkirmishBase==this);Value(unit.mSkirmishItem==&item);
    }
};
} // namespace skirmbase

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    skirmbase::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return skirmbase::Cases<skirmbase::Native>(argc,argv);
}
