#include "../src/moho/SimFrame.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/SimVectorCount.h"
#include "sti_sound.h"
#include "framecopies_fixture.h"
#include <tuple>

namespace framecopies {
using namespace Moho;
static auto owner=std::make_shared<CAniPose>();
using Streams=std::tuple<STISoundRequests,decltype(SimFrame::mCameraShakes),
    decltype(SimFrame::mProjectileCameras),decltype(SimFrame::mUnitUpgrades),
    decltype(SimFrame::mRemovedLights),decltype(SimFrame::mEntityPoses),decltype(SimFrame::mSceneRequests)>;

template<Kind K> struct Native {
    using Stream=std::tuple_element_t<K,Streams>;
    Stream v;
    Native(U n,U seed) {
        v.reserve(n);
        for (U j=0;j<n;++j) {
            U i=seed+j;
            if constexpr (K==Sound) {
                auto& r=v.emplace_back(sounds::Name(i).c_str());
                sounds::Fill(r,i);
            } else if constexpr (K==Scene) {
                auto name=Text(i),arg=Text(i+17);
                v.emplace_back(Value(i,2),i%3?name.c_str():nullptr,i%2,i%4?arg.c_str():nullptr);
            } else if constexpr (K==Pose) {
                auto& p=v.emplace_back();
                p.first={Value(i,0)};
                if (i%3) p.second=owner;
            } else {
                U words[7]{};
                Fields(words,i,K);
                if constexpr (K==Upgrade) v.emplace_back(EntId{words[0]},EntId{words[1]});
                else {
                    auto& item=v.emplace_back();
                    std::memcpy(&item,words,sizeof item);
                }
            }
        }
    }
    static Stream Copy(const Stream& src) {
        if constexpr (K==Shake) return CopyCameraShakes(src);
        else return src;
    }
    Native(const Native& other):v(Copy(other.v)) {}
    void Assign(const Native& other) {
        if constexpr (K==Shake) AssignCameraShakes(v,other.v);
        else v=other.v;
    }
    void Erase(U first,U last) {
        auto next=v.erase(v.begin()+first,v.begin()+last);
        Check(next==v.begin()+first);
    }
    void Trace() const {
        Show(U(v.size()));Show(U(v.capacity()));
        if constexpr (K==Pose) Show(U(owner.use_count()));
        for (auto& item:v) {
            if constexpr (K==Sound) sounds::Trace(item);
            else if constexpr (K==Scene) {
                Show(item.mKind);Show(item.mFlag);
                SceneText(item.mName.Data());
                SceneText(item.mArgument.Data());
            } else if constexpr (K==Pose) {
                Show(item.first.value);Show(item.second==owner);
            } else if constexpr (K==Upgrade) {
                Show(item.first.value);Show(item.second.value);
            } else sticmd::Raw(&item,sizeof item);
        }
    }
};
template<U Stride> void Limit() {
    constexpr U max=0xffffffffu/Stride;
    Check(SimVectorCount<Stride>(max)==max);
    try { (void)SimVectorCount<Stride>(max+1); }
    catch (const std::length_error& e) {
        Check(std::strcmp(e.what(),"vector<T> too long")==0);
        return;
    }
    std::abort();
}
} // namespace framecopies

int main(int argc,char** argv) {
    using framecopies::Limit;
    Limit<60>();Limit<28>();Limit<12>();Limit<8>();Limit<4>();
    int rc=framecopies::Cases<framecopies::Native>(argc,argv);
    framecopies::Check(framecopies::owner.use_count()==1);
    return rc;
}
