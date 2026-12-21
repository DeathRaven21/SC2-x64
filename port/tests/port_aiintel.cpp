#include "ai_brain_lua.h"
#include "blueprint_types.h"
#include "aiintel_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/AiReconDB.h"
#include "gpg/Archive.h"
#include <windows.h>

namespace aiintel {
using namespace aibrain64;
using namespace gpg;
static RType* type;
struct Native final : Probe,CAiReconDBImpl {
    Catalog rules;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    Native() { army.mRecon=this; }
    ~Native() override { army.mRecon=nullptr; }
    static void Register() {
        SKIRMISH_RegisterIntel();
        SKIRMISH_RegisterIntel();
        SER_RunHelpers();
        type=bptest::Describe<AiSkirmishIntelData>();
    }
    static void Finish() {}
    using CAiReconDBImpl::Visibility;
    unsigned Visibility(Vector3 v,U mask) const override { return Query(v.x,v.y,v.z,mask); }
    void Init(Trial test) {
        t=test;
        count=0;
        sim.mTick=int(test.Tick());
        strategy.mScoutPoints.clear();
        strategy.mScoutPoints.resize(test.Count());
    }
    void Refresh(U j,Trial test) {
        auto& p=strategy.mScoutPoints[j];
        auto ref=p.GetDerivedObjectRef();
        Require(ref.mObj==&p && ref.mType==type && p.GetClass()==type && !p.mRadar && !p.mSonar && !p.mLOS);
        p.mPosition={test.X(j),42.f,test.Z(j)};
        p.mRadar=test.Start(j); p.mSonar=test.i; p.mLOS=test.Start(j)-1;
        p.Update(brain);
    }
    bool Need(U age) { return strategy.NeedScouting(age); }
    void Write(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& p:strategy.mScoutPoints) a.Write(type,&p,nullptr);
    }
    void Restore(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& p:strategy.mScoutPoints) {
            auto old=p;
            p={};
            a.Read(type,&p,nullptr);
            Require(p.mRadar==old.mRadar && p.mSonar==old.mSonar && p.mLOS==old.mLOS &&
                    !std::memcmp(&p.mPosition,&old.mPosition,12));
        }
    }
};
} // namespace aiintel
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aiintel::Cases<aiintel::Native>(argc>1 ? std::atoi(argv[1]):512,"aiintel64.tmp");
}
