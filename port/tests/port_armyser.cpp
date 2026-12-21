#include "armyser_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/ResearchTask.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SimReflect.h"

namespace armyser {
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    static void Register() {
        CArmyImpl::RegisterArchive();
        SER_RunHelpers();
        bptest::Describe<CArmyImpl>();
    }
    static void Finish() {}
    void Fill(CArmyImpl& army,const Sample& d) {
        army.mSim=&sim;
        army.mConstant.mIndex=d.Army();
        army.mVariable.mPersonality=Name(d.i);
        army.mVariable.mSets[0].Add(d.i+5);
        army.SetCreateArgument(d.Argument());
        army.SetUnitCap(d.Cap()); army.SetIgnoreUnitCap(d.i&32);
        army.mFirstUnitOrdinal=d.Value(0);
        army.mLastUnitOrdinal=army.mFirstUnitOrdinal+d.Count();
        army.mUnitSets.resize(d.Count());
        army.mPathLand=int(d.Path(1)); army.mPathSea=int(d.Path(2)); army.mPathBoth=int(d.Path(3));
        for (U j=0;j<d.Count();++j) {
            auto& def=army.mResearch[d.Key(j)];
            def.mLevel=d.Value(j); def.mFlags=d.Value(j+2); def.mName=Name(d.i+j);
            army.mResearchSync[d.Key(j)]={d.Value(j+4),d.Value(j+6)};
        }
        if (d.Economy()) {
            auto& e=army.mEconomy;
            e=std::make_unique<CEconomy>();
            e->mSim=&sim; e->mArmyIndex=d.Army(); e->mGiven.mEnergy=d.Cap();
            e->mSharing=bool(d.i&16);
        }
        if (d.Stats()) {
            army.mStats=std::make_unique<CArmyStats>();
            army.mStats->Set("Units_Active",int(d.Value(5)));
        }
        if (d.Influence()) {
            army.mInfluenceOwner=std::make_unique<CInfluenceMap>();
            army.mInfluenceMap=army.mInfluenceOwner.get();
            army.mInfluenceMap->mArmy=&army;
            army.mInfluenceMap->mCellSize=16;
        }
        if (d.Queue()) {
            army.mQueueOwner=std::make_unique<CResearchQueue>(&army);
            army.mResearchQueue=army.mQueueOwner.get();
            army.mResearchQueue->mUnknown20=d.Value(9);
        }
        if (d.Dispatch()) {
            auto p=std::make_unique<IResearchDispatchImpl>();
            p->mArmy=&army; p->mSim=&sim; p->mState=int(d.Value(6));
            p->mResult=EResearchResult(d.Value(7));
            p->mPopNext=d.i&1;
            p->mQueue=army.mResearchQueue;
            if (d.i&64) p->mQueue->Subscribe(*p);
            army.mResearchDispatch=p.get();
            army.mDispatchOwner=std::move(p);
        }
    }
    void Write(FILE* file,U i) {
        CArmyImpl army;
        Fill(army,{i});
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(REF_Make(&sim));
        a.PreRegisterOwned(REF_Make(&army));
        auto* type=RTYPE_Of<CArmyImpl>();
        if (i%3) a.Write(type,&army,nullptr);
        else type->mSerSave(&a,&army,0,nullptr);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        CArmyImpl army;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(REF_Make(&sim));
        a.PreRegister(REF_Make(&army));
        auto* type=RTYPE_Of<CArmyImpl>();
        if (i%3) a.Read(type,&army,nullptr);
        else type->mSerLoad(&a,&army,0,nullptr);
        Require(army.mSim==&sim && army.mConstant.mIndex==d.Army());
        Require(army.mVariable.mPersonality==Name(i) && army.mVariable.mSets[0].Contains(i+5));
        Require(army.mCreateArgument==d.Argument());
        Require(army.UnitCap()==d.Cap() && army.IgnoreUnitCap()==bool(i&32));
        Require(army.mPathLand==int(d.Path(1)) && army.mPathSea==int(d.Path(2)) &&
                army.mPathBoth==int(d.Path(3)));
        Require(army.mUnitSets.size()==d.Count() && army.mFirstUnitOrdinal==d.Value(0));
        Require(army.mLastUnitOrdinal==d.Value(0)+d.Count());
        for (auto& set:army.mUnitSets) Require(set.mMembers.empty());
        Require(army.mResearch.size()==d.Count() && army.mResearchSync.size()==d.Count());
        for (U j=0;j<d.Count();++j) {
            auto& def=army.mResearch.at(d.Key(j));
            auto& sync=army.mResearchSync.at(d.Key(j));
            Require(def.mLevel==d.Value(j) && def.mFlags==d.Value(j+2) && def.mName==Name(i+j));
            Require(sync.mWord0==d.Value(j+4) && sync.mWord4==d.Value(j+6));
        }
        Require(bool(army.GetEconomy())==d.Economy() && bool(army.GetStats())==d.Stats());
        Require(bool(army.mInfluenceMap)==d.Influence() && bool(army.mResearchQueue)==d.Queue());
        Require(bool(army.mResearchDispatch)==d.Dispatch());
        if (auto* stats=army.GetStats()) {
            auto* active=stats->Find("Units_Active");
            Require(active && active->mValue.load()==int(d.Value(5)));
        }
        if (auto* e=army.GetEconomy()) {
            Require(e->mArmyIndex==d.Army() && e->mSim==&sim);
            Require(e->mSharing==bool(i&16) && e->mGiven.mEnergy==d.Cap());
        }
        if (auto* map=army.GetInfluenceMap()) Require(map->mArmy==&army && map->mCellSize==16);
        if (auto* q=army.mResearchQueue) Require(q->mArmy==&army && q->mUnknown20==d.Value(9));
        if (auto* p=dynamic_cast<IResearchDispatchImpl*>(army.mResearchDispatch)) {
            Require(p->mArmy==&army && p->mSim==&sim && p->mState==int(d.Value(6)));
            Require(U(p->mResult)==d.Value(7));
            Require(p->mQueue==army.mResearchQueue && p->mPopNext==bool(i&1));
        } else Require(!d.Dispatch());
    }
};
} // namespace armyser

int main(int argc,char** argv) {
    try { return simarmy::Cases<armyser::Native>(argc>1 ? std::atoi(argv[1]):512,"armyser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"armyser %s\n",e.what()); return 2; }
}
