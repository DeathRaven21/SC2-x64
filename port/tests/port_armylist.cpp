#include "armylist_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmyArchive.h"
#include "../src/moho/SimArmyReflect.h"

namespace armylist {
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
    void Write(FILE* file,const Sample& s) {
        CArmyImpl armies[8];
        for (U i=0;i<s.Count();++i) {
            auto& army=armies[i];
            army.mSim=&sim;
            army.mConstant.mIndex=s.Index(i);
            sim.mArmies.push_back(s.Empty(i)?nullptr:&army);
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        a.PreRegisterOwned(REF_Make(&sim));
        auto* selected=s.Count()?sim.mArmies[s.Pick()]:nullptr;
        RRef owner{};
        if (s.Forward()) WriteSimArmy(a,selected,&owner);
        WriteSimArmies(a,sim);
        WriteSimArmy(a,selected,&owner);
        Require(!a.mResets);
    }
    void Read(FILE* file,const Sample& s) {
        sim.mArmies.resize(s.Prior());
        std::vector<std::unique_ptr<CArmyImpl>> owned;
        SimArmy *early=nullptr,*late=nullptr;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
            a.PreRegister(REF_Make(&sim));
            RRef owner{};
            if (s.Forward()) ReadSimArmy(a,early,&owner);
            ReadSimArmies(a,sim,owned);
            ReadSimArmy(a,late,&owner);
            for (auto& ptr:a.mPointers) Require(ptr.mState==kTrackOwned);
        }
        Require(sim.mArmies.size()==s.Count());
        auto* expected=s.Count()?sim.mArmies[s.Pick()]:nullptr;
        Require(expected==late && (!s.Forward() || expected==early));
        U next=0;
        for (U i=0;i<s.Count();++i) {
            auto* army=sim.mArmies[i];
            if (s.Empty(i)) Require(!army);
            else {
                Require(army==owned.at(next++).get());
                Require(army->GetSim()==&sim && army->mConstant.mIndex==s.Index(i));
            }
        }
        Require(next==owned.size());
    }
};
} // namespace armylist
int main(int argc,char** argv) {
    return armylist::Run<armylist::Native>(argc,argv);
}
