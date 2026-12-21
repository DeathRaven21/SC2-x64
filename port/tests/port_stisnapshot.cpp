#include "sti_sound.h"
#include "sti_command_copy.h"
#include "stisnapshot_fixture.h"
#include "../src/moho/STISnapshot.h"
#include "../src/moho/AniPose.h"
#include <stdexcept>

namespace snaps {
using namespace Moho;
static Counts Array(const STIVectorCounts& c) {
    return {c.mSounds,c.mArmies,c.mEntities,c.mUnits,c.mCommands,c.mResearch};
}
static void Text(const std::string& s) { Payload(s.data(),U(s.size())); }

struct Native {
    std::shared_ptr<CAniPose> owner=std::make_shared<CAniPose>();
    STISnapshotVectors v;
    ~Native() {
        v.mUnits.clear();
        Check(owner.use_count()==1);
    }
    void Reserve(const Counts& a) { v.Reserve({a[0],a[1],a[2],a[3],a[4],a[5]}); }
    void CountsAndCapacity() {
        for (auto n:Array(v.Counts())) Show(n);
        Show(U(v.mSounds.capacity()));
        Show(U(v.mArmies.capacity()));
        Show(U(v.mEntities.capacity()));
        Show(U(v.mUnits.capacity()));
        Show(U(v.mCommands.capacity()));
        Show(U(v.mResearch.capacity()));
    }
    void Fill(U i,const Counts& used) {
        for (U j=0;j<used[0];++j) {
            auto& r=v.mSounds.emplace_back(sounds::Name(i+j).c_str());
            sounds::Fill(r,i+j);
        }
        for (U j=0;j<used[1];++j) {
            auto& r=v.mArmies.emplace_back();
            r.mPersonality=Name(i+j);
            r.mPlayerColor=Key(i+j,1);
            r.mSets[0].Add(3);
            r.mSets[0].Add(200+i+j);
            ArmyAbilityInfo entries[2];
            for (U k=0;k<2;++k) {
                entries[k].mName=Name(i+j+k);
                entries[k].mRemainingUses=int(Key(i+j,k));
            }
            r.mAbilities.InsertRange(r.mAbilities.end(),entries,entries+1+(i+j)%2);
        }
        for (U j=0;j<used[2];++j) {
            auto& r=v.mEntities.emplace_back();
            r.mId={Key(i+j,2)};
            r.mData.mUnknown18=int(Key(i+j,6));
            r.mData.mUnknown60=floats::FromBits(sticmd::Float(i+j,6));
            SSTIEntityAttachInfo a[]{{{i}},{{j}},{{i+j}}};
            auto& list=r.mData.mAttachments;
            list.InsertRange(list.end(),a,a+(i+j)%4);
        }
        for (U j=0;j<used[3];++j) {
            auto& r=v.mUnits.emplace_back();
            r.mId={Key(i+j,3)};
            r.mUnknown458=Key(i+j,7);
            r.mData.mUnknown78[0]=Name(i+j);
            r.mData.mPoses[0]=owner;
            for (U k=0;k<(i+j)%14;++k) AppendUnitId(r.mData.mLocalIds[1],{Value(i+j,k)});
            auto& set=r.mData.mAttributes.mCategory.mSet;
            set.Add(3);
            set.Add(300+i+j);
        }
        for (U j=0;j<used[4];++j) {
            auto& r=v.mCommands.emplace_back();
            r.mId=int(Key(i+j,4));
            sticmd::Fill(r.mData,i+j);
        }
        for (U j=0;j<used[5];++j) {
            auto& r=v.mResearch.emplace_back();
            r.mId={Key(i+j,5)};
            r.mData.mUnknown00=int(Key(i+j,8));
            r.mData.mType=EResearchCommandType((i+j)%2);
            r.mData.mWord8=Key(i+j,9);
        }
        Check(Array(v.Counts())==used);
    }
    void CopyChecks() const {
        STISnapshotVectors copy(v);
        Check(Array(copy.Counts())==Array(v.Counts()));
        for (U j=0;j<copy.mArmies.size();++j) {
            auto& a=copy.mArmies[j];
            auto& src=v.mArmies[j];
            Check(a.mAbilities.begin()!=src.mAbilities.begin());
            Check(a.mSets[0].mWords.begin()!=src.mSets[0].mWords.begin());
            Check(a.mAbilities[0].mName==src.mAbilities[0].mName);
        }
        for (U j=0;j<copy.mEntities.size();++j)
            Check(copy.mEntities[j].mData.mAttachments.begin()!=v.mEntities[j].mData.mAttachments.begin());
        for (U j=0;j<copy.mUnits.size();++j) {
            auto& a=copy.mUnits[j];
            auto& src=v.mUnits[j];
            Check(a.mUnknown458==src.mUnknown458 && a.mData.mPoses[0]==owner);
            Check(a.mData.mLocalIds[1].begin()!=src.mData.mLocalIds[1].begin());
        }
        for (U j=0;j<copy.mCommands.size();++j) {
            auto& a=copy.mCommands[j].mData;
            auto& src=v.mCommands[j].mData;
            Check(a.mEntities.begin()!=src.mEntities.begin() && a.mCells.begin()!=src.mCells.begin());
        }
        Check(U(owner.use_count())==1+2*v.mUnits.size());
    }
    void Trace(U) {
        CopyChecks();
        for (const auto& r:v.mSounds) sounds::Trace(r);
        for (const auto& r:v.mArmies) {
            Text(r.mPersonality);
            Show(r.mPlayerColor);
            for (auto word:r.mSets[0].mWords) Show(word);
            for (const auto& a:r.mAbilities) { Text(a.mName); Show(a.mRemainingUses); }
        }
        for (const auto& r:v.mEntities) {
            Show(r.mId.value);
            Show(r.mData.mUnknown18);
            Show(floats::Bits(r.mData.mUnknown60));
            for (const auto& a:r.mData.mAttachments) Show(a.mEntity.value);
        }
        Show(U(owner.use_count()));
        for (auto& r:v.mUnits) {
            Show(r.mId.value);
            Show(r.mUnknown458);
            Text(r.mData.mUnknown78[0]);
            Check(r.mData.mPoses[0]==owner);
            for (auto id:r.mData.mLocalIds[1]) Show(id.value);
            auto& set=r.mData.mAttributes.mCategory.mSet;
            for (auto word:set.mWords) Show(word);
            set.ResetStorage();
            Check(set.mWords.empty() && set.mWords.capacity()==2);
        }
        for (const auto& r:v.mCommands) { Show(r.mId); sticmd::Trace(r.mData); }
        for (const auto& r:v.mResearch) {
            Show(r.mId.value);
            Show(r.mData.mUnknown00);
            Show(r.mData.mType);
            Show(r.mData.mWord8);
        }
    }
};

void Limits() {
    constexpr U max[]{0x4444444,0x888888,0xdd67c8,0x3a83a8,0x1ffffff,0xfffffff};
    for (U i=0;i<6;++i) {
        Native d;
        Counts a{{1,1,1,1,1,1}};
        a[i]=max[i]+1;
        try { d.Reserve(a); std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
        auto& v=d.v;
        Counts cap{U(v.mSounds.capacity()),U(v.mArmies.capacity()),U(v.mEntities.capacity()),
                   U(v.mUnits.capacity()),U(v.mCommands.capacity()),U(v.mResearch.capacity())};
        for (U k=0;k<6;++k) Check(cap[k]==U(k<i));
    }
}
} // namespace snaps

int main(int argc,char** argv) {
    snaps::Limits();
    snaps::Cases<snaps::Native>(argc>1 ? std::atoi(argv[1]) : 256);
}
