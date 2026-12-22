#include "../src/moho/SimFrame.h"
#include "../src/moho/AniPose.h"
#include "sti_sound.h"
#include "sti_command_copy.h"
#include "framevectors_fixture.h"

namespace framevectors {
using namespace Moho;
struct Native {
    Trial q;
    std::shared_ptr<CAniPose> owner=std::make_shared<CAniPose>();
    SimFrame frame{};
    template<class T> void Release(std::vector<T>& items) {
        auto trace=[&] { Show(U(items.size()),items.capacity()!=0,U(owner.use_count())); };
        trace();
        std::vector<T>{}.swap(items);
        Check(items.empty() && !items.capacity() && owner.use_count()==1);
        trace();
    }
    template<class T,class F> void Array(std::vector<T>& items,F fill) {
        items.reserve(q.Capacity());
        for (U j=0;j<q.Size();++j) fill(items.emplace_back(),j);
        Release(items);
    }
    template<class T> void Plain(std::vector<T>& items) {
        Array(items,[](T&,U){});
    }
    void Events() {
        auto& scenes=frame.mSceneRequests;
        scenes.reserve(q.Capacity());
        for (U j=0;j<q.Size();++j) {
            auto name=q.Name(j),arg=q.Name(j+1);
            scenes.emplace_back(q.i+j,j%3 ? name.c_str():nullptr,false,j%2 ? arg.c_str():nullptr);
        }
        Release(scenes);
        std::vector<SimSyncDiscrepancy> discrepancies;
        Plain(discrepancies);
        Array(frame.mEntityPoses,[&](auto& p,U j){ if (q.Shared(j)) p.second=owner; });
        Plain(frame.mRemovedLights);
        Plain(frame.mUnitUpgrades);
        Plain(frame.mProjectileCameras);
        Plain(frame.mCameraShakes);
    }
    void Decals() {
        auto& decals=frame.mAddedDecals;
        decals.reserve(q.Capacity());
        for (U j=0;j<q.Size();++j) {
            auto& d=decals.emplace_back();
            d.mTextures={q.Name(j),q.Name(j+1)};
            d.mType=q.Name(j+2);
        }
        if (q.Keep()<decals.size()) decals.pop_back();
        decals.resize(q.Keep());
        for (auto& d:decals)
            std::printf(" %u %u %u",U(d.mTextures[0].size()),U(d.mTextures[1].size()),U(d.mType.size()));
        Release(decals);
    }
    void Updates() {
        auto& v=frame.mUpdates;
        Plain(v.mHiddenResearchIds);
        Plain(v.mRemovedResearchIds);
        Plain(v.mResearch);
        Plain(v.mNewResearch);
        Array(v.mCommands,[&](auto& p,U j){ sticmd::Fill(p.mData,q.i+j); });
        Array(v.mNewCommands,[&](auto& p,U j){ p.mData=q.Name(j); });
        Plain(frame.mHiddenEntities);
        Array(v.mUnits,[&](auto& p,U j){
            p.mData.mUnknown78[0]=q.Name(j);
            if (q.Shared(j)) p.mData.mPoses[0]=owner;
        });
        Array(v.mEntities,[&](auto& p,U j){
            SSTIEntityAttachInfo ids[]{{{q.i}},{{j}},{{q.i+j}}};
            auto& list=p.mData.mAttachments;
            list.InsertRange(list.end(),ids,ids+(q.i+j)%4);
        });
        Array(frame.mNewUnits,[&](auto& p,U j){
            if (q.Shared(j)) p.mUnit.mStats={owner,reinterpret_cast<Stats<StatItem>*>(owner.get())};
        });
        Plain(frame.mNewEntities);
        Array(v.mArmies,[&](auto& p,U j){
            p.mPersonality=q.Name(j);
            p.mSets[0].Add(250+j);
        });
        auto& armies=frame.mNewArmies;
        armies.reserve(q.Capacity());
        for (U j=0;j<q.Size();++j) {
            auto& a=armies.emplace_back();
            a.mArmyName=q.Name(j);
            a.mPlayerName=q.Name(j+1);
        }
        armies.resize(q.Keep());
        Release(armies);
        v.mSounds.reserve(q.Capacity());
        for (U j=0;j<q.Size();++j) {
            auto& s=v.mSounds.emplace_back(sounds::Name(q.i+j).c_str());
            sounds::Fill(s,q.i+j);
        }
        Release(v.mSounds);
    }
};
} // namespace framevectors
int main(int argc,char** argv) {
    return framevectors::Cases<framevectors::Native>(argc,argv);
}
