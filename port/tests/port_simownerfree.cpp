#include "../src/moho/AbilityEffects.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimulationMap.h"
#include "simownerfree_fixture.h"

namespace ownerfree {
using namespace Moho;
struct Effect : IEffectManager {
    U index;
    explicit Effect(U n) : index(n) {}
    ~Effect() override { Show(0x100+index); }
    IEffect* CreateAttached(Entity&,int,const char*,int,bool) override { std::abort(); }
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override { std::abort(); }
    void Destroy(IEffect&) override { std::abort(); }
};

// The native SimBoot owners are unique_ptrs. Exercise their reset and
// final release independently, including the partial initialization cases.
template<class T,class Create,class Read>
void Exercise(Trial x,Create create,Read read) {
    std::unique_ptr<T> owner(x.Initial() ? create(0):nullptr);
    Show(owner ? read(*owner,0):~0u);
    if (x.Reset()) {
        auto* next=x.Replacement() ? create(1):nullptr;
        owner.reset(next);
        Check(owner.get()==next);
        Show(owner ? read(*owner,1):~0u);
    }
}
struct Native {
    Sim sim[2];
    std::unique_ptr<STIMap> map[2];
    void Test(Trial x) {
        switch (x.kind) {
        case Effects:
            Exercise<IEffectManager>(x,[](U i){ return new Effect(i); },
                [](IEffectManager& p,U){ return static_cast<Effect&>(p).index; });
            break;
        case Map:
            Exercise<STIMap>(x,[&](U i){ return new STIMap(x.Width(i),8); },
                [](STIMap& p,U){ return p.Width(); });
            break;
        case Construction:
            Exercise<AiConstructionUtility>(x,[&](U i){ return new AiConstructionUtility(sim[i]); },
                [&](AiConstructionUtility& p,U i){ return p.mSim==sim+i; });
            break;
        case Graphs:
            Exercise<AiMarkerUtility>(x,[&](U i) {
                auto owner=std::make_unique<AiMarkerUtility>(sim+i);
                owner->Add(MARKERTYPE_DefensivePoint,{},label);
                return owner.release();
            },[](AiMarkerUtility& p,U){ return p.mMarkers.at(MARKERTYPE_DefensivePoint).size(); });
            break;
        case Skirmish:
            Exercise<AiSkirmishGlobalUtility>(x,[&](U i){
                auto* owner=new AiSkirmishGlobalUtility;
                owner->mSim=sim+i;
                return owner;
            },[&](AiSkirmishGlobalUtility& p,U i){ return p.mSim==sim+i; });
            break;
        case Random:
            Exercise<CRandomStream>(x,[&](U i){ return new CRandomStream(x.Seed(i)); },
                [](CRandomStream& p,U){ return p.mTwister.mState[0]; });
            break;
        case Terrain:
            Exercise<SimulationMap>(x,[&](U i) {
                map[i]=std::make_unique<STIMap>(x.Width(i),8);
                sim[i].mMap=map[i].get();
                return new SimulationMap(sim[i]);
            },[&](SimulationMap&,U i){ return sim[i].mOccupancy->ground.mWidth; });
            for (auto& s:sim) Check(!s.mOccupancy && !s.mPathGrids && !s.mGroupPlanner);
            break;
        default: std::abort();
        }
    }
};
} // namespace ownerfree

int main(int argc,char** argv) {
    return ownerfree::Run<ownerfree::Native>(argc,argv);
}
