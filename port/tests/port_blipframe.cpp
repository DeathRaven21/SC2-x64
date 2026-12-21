#include "blipframe_fixture.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/SimArmy.h"

namespace blipframe {
using namespace Moho;
struct Native {
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army[3];
    Sim sim;
    Unit source;
    ReconBlip blip{&sim};
    SimFrame frame;
    void Play(Trial q) {
        sim.mPreviousFocusArmy=q.viewer;
        sim.mFocusArmy=q.Flag(0) ? ~0u:q.viewer;
        for (U i=0;i<3;++i) {
            army[i].mConstant.mIndex=i==q.viewer?q.slot:i;
            sim.mArmies.push_back(army+i);
        }
        source.mVariable.mAttributes.mWords[0]=q.Word(3);
        source.mUnitVariable.mUnknown04[2]=q.Flag(1)?int(q.mask):0;
        blip.mVariable.mAttributes.mWords[0]=q.Word(4);
        blip.mVariable.mUnknown115=q.Flag(2);
        blip.mUnitVariable.mUnknown04[2]=7;
        blip.mConstant.mEntity={q.Word(8)};
        blip.mUnitConstant.mUnknown0C=q.Flag(3);
        blip.mUnknown1A3=q.Flag(4);
        if (q.Flag(5)) blip.mSource.Set(&source);
        auto old=std::make_shared<CAniPose>(),now=std::make_shared<CAniPose>();
        auto mesh=std::make_shared<int>();
        blip.mPerArmy.resize(3);
        for (U i=0;i<3;++i) {
            blip.mUnitConstant.mValues[i]=floats::FromBits(q.Value(20+i));
            auto& v=blip.mPerArmy[i];
            v.mVisible=q.Flag(i+6);
            v.mFlags=q.Word(i);
            v.mHealth=floats::FromBits(q.Value(i));
            v.mMaxHealth=floats::FromBits(q.Value(3+i));
            v.mBuildProgress=floats::FromBits(q.Value(6+i));
            v.mDead=q.Flag(i+9);
            if (q.Flag(i+12)) v.mMesh=reinterpret_cast<RMeshBlueprint*>(mesh.get());
            if (q.Flag(i+15)) v.mScmResource=std::shared_ptr<RScmResource>(mesh,reinterpret_cast<RScmResource*>(mesh.get()));
            if (q.Flag(i+18)) v.mPoses[0]=old;
            if (q.Flag(i+21)) v.mPoses[1]=now;
        }
        PublishEntity(frame,blip);
        Show(blip.mUnknown1A3);Show(blip.mVariable.mAttributes.mWords[0]);
        Show(blip.mVariable.mUnknown115);Show(blip.mUnitVariable.mUnknown04[2]);
        Show(U(frame.mNewEntities.size()));Show(U(frame.mNewUnits.size()));
        for (auto& item:frame.mNewUnits) {
            Show(item.mEntity.mEntity.value);Show(item.mUnit.mUnknown0C);
            for (float x:item.mUnit.mValues) Show(Bits(x));
        }
        Show(U(frame.mHiddenEntities.size()));
        Show(U(frame.mUpdates.mUnits.size()));
        for (auto& item:frame.mUpdates.mUnits) {
            Show(item.mId.value);Show(item.mUnknown458);Show(item.mData.mUnknown04[2]);
            Show(item.mData.mPoses[0]==old);Show(item.mData.mPoses[1]==now);
        }
        Show(U(frame.mUpdates.mEntities.size()));
        for (auto& item:frame.mUpdates.mEntities) {
            auto& v=item.mData;
            Show(item.mId.value);Show(v.mMesh!=nullptr);Show(bool(v.mScmResource));
            Show(Bits(v.mUnknown1C[0]));Show(Bits(v.mUnknown1C[1]));
            Show(Bits(v.mUnknown64));Show(v.mUnknown115);
        }
        Show(U(old.use_count()));Show(U(now.use_count()));Show(U(mesh.use_count()));
    }
};
} // namespace blipframe
int main(int argc,char** argv) { return blipframe::Cases<blipframe::Native>(argc,argv); }
