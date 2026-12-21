#include "unitsample_fixture.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"

namespace unitsample {
using namespace Moho;
struct Rules : RRuleGameRules {
    int ordinal=0;
    int NextBlueprintOrdinal() override { return ++ordinal; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Attacker : IAiAttacker {
    UnitWeapon* slots[3]{};
    U count=0;
    void SetDesiredTarget(const SCommandTarget&) override {}
    unsigned WeaponCount() const override { return count; }
    UnitWeapon* WeaponAt(unsigned i) const override { return slots[i]; }
};
struct Silo : IAiSiloBuild {
    U base=0;
    int Queued(int i) const override { return int(base+i); }
    int Ammo(int i) override { return int(base+3+i); }
    int Capacity(int i) const override { return int(base+6+i); }
    bool Full(int) override { std::abort(); }
    const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
};
struct Native {
    Rules rules;
    RWeaponBlueprint bp[3]{{"a",&rules},{"b",&rules},{"c",&rules}};
    UnitWeapon guns[3];
    Attacker attacker;
    Silo silo;
    Sim sim;
    ReconBlip blip;
    Unit owner{&sim},target[4];
    SimFrame frame;
    Native() {
        owner.mActor=std::make_unique<CAniActor>();
        blip.mSim=&sim;
        auto& refs=owner.EnsureLifecycle().mReconBlips;
        *refs.mEnd++=&blip;
    }
    ~Native() {
        owner.mAttacker=nullptr;owner.mSiloBuild=nullptr;
        auto& refs=owner.EnsureLifecycle().mReconBlips;
        refs.mEnd=refs.mStart;
    }
    void TraceCat(const EntityCategory& c) {
        Show(c.mSet.mFirstWord);Show(U(c.mSet.mWords.size()));
        for (auto word:c.mSet.mWords) Show(word);
    }
    U published[2]{},index=0;
    void Trace(const SSTIUnitVariableData& v,U known) {
        Show(v.mUnknown00.value);
        for (auto id:v.mUnknownD4) Show(id.value);
        for (auto& row:v.mUnknown3C) for (int k:row) Show(k);
        for (auto& p:v.mPoses) Show(bool(p));
        Show(U(v.mWeapons.size()));
        for (auto& w:v.mWeapons) {
            TraceCat(w.mUnknown00);TraceCat(w.mUnknown28);Show(w.mLayer);
            for (auto& c:w.mTargetRestrictByLayer) TraceCat(c);
            Show(Bits(w.mUnknown120));Show(Bits(w.mUnknown124));Show(Bits(w.mUnknown128));if (known&1u) Show(w.mUnknown12C);
            known>>=1;
        }
    }
    void Play(Trial q) {
        auto& unit=owner.mUnitVariable;
        owner.mConstant.mEntity={q.Word(0)};
        for (U j=0;j<3;++j) {
            auto& w=guns[j];
            w.mFlags7C=q.Layer(j);
            w.mAttributes.mMinRadius=floats::FromBits(q.Word(10+j));
            w.mAttributes.mMaxRadius=floats::FromBits(q.Word(20+j));
            bp[j].mEffectiveRadius=floats::FromBits(q.Radius(j));
            w.mTargetRestrictDisallow.mSet.Add(q.Ordinal(j));
            w.mTargetRestrictOnlyAllow.mSet.Add(q.Ordinal(j)+29);
            auto& c=bp[j].mTargetRestrictByLayer.mLayers[ELayer(q.Key(j))];
            c.mSet.Add(q.Ordinal(j));c.mSet.Add(q.Ordinal(j)+136);
        }
        for (U pass=0;pass<2;++pass) {
            for (U i=0;i<4;++i) target[i].mConstant.mEntity={q.Word(70+4*pass+i)};
            owner.mRelatedUnit.Set(q.Flag(3+pass)?&target[0]:nullptr);
            owner.mBuildTarget.Set(q.Flag(4+pass)?&target[1]:nullptr);
            owner.mGuardTarget.Set(q.Flag(5+pass)?&target[2]:nullptr);
            owner.mAttackTarget.Set(q.Flag(6+pass)?&target[3]:nullptr);
            owner.mUnknown9B2=q.Refresh(pass);
            owner.mVariable.mUnknown119=q.Flag(pass);
            owner.mVariable.mUnknown115=pass && q.Flag(26);
            owner.mUnknown1A1=pass && q.Flag(27);
            owner.mUnknown1A2=q.Flag(28+pass);
            silo.base=q.Word(41+pass);owner.mSiloBuild=q.Flag(8+pass)?&silo:nullptr;
            owner.mAttacker=q.Flag(30+pass)?&attacker:nullptr;
            attacker.count=q.Count(pass);
            for (U j=0;j<3;++j) {
                attacker.slots[j]=q.Slot(pass,j)?&guns[j]:nullptr;
                guns[j].mBlueprint=q.Blueprint(pass,j)?&bp[j]:nullptr;
                guns[j].mEnabled=q.Flag(j+pass);
            }
            auto& actor=*owner.mActor;
            auto current=actor.mPose,prev=actor.mPrevious;
            PublishEntity(frame,owner);
            Show(owner.mUnknown9B2);Show(blip.mVariable.mUnknown119);Show(blip.mDirty.mNext!=&blip.mDirty);
            Show(current==unit.mPoses[1]);Show(prev==unit.mPoses[0]);
            Show(current==actor.mPrevious);Show(current!=actor.mPose);
            Trace(unit,q.Known(pass));
            auto count=U(frame.mUpdates.mUnits.size());
            if (count>index) published[index++]=q.Known(pass);
        }
        index=0;
        Show(U(frame.mUpdates.mUnits.size()));
        for (auto& item:frame.mUpdates.mUnits) Trace(item.mData,published[index++]);
    }
};
} // namespace unitsample
int main(int argc,char** argv) { return unitsample::Cases<unitsample::Native>(argc,argv); }
