#include "navindex_fixture.h"
#include "../src/moho/NavigationIndex.h"

namespace navindex {
using namespace Moho;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    NavigationPlanner planner;
    Agent agents[count];
    Native() {
        for (U i=0;i<count;++i) {
            agents[i].mTag=std::uint8_t(i);
            agents[i].mFlagsA0=1;
        }
    }
    void Apply(const Step& q) {
        auto& a=agents[q.agent];
        a.mRadius=q.radius;a.mPadding=q.padding;a.mIndexMask=q.mask;
        a.mUnknownF0=42;a.mUnknownF2=q.push ? 3:0;
        a.mPush={100,-100};
        if (q.op==0 || q.op==1) {
            a.StorePosition({q.x,0,q.z});
            planner.ChangeAgentLayer(a,q.plane);
        } else if (q.op==2) planner.Unregister(a);
        else if (q.op==3) planner.ChangeAgentLayer(a,255);
        else if (q.op==4) {
            if (a.mIndex) {
                bool moved=a.mIndex->Move(a,{q.x,q.z});
                a.mPosition.x=q.x;a.mPosition.z=q.z;
                Value(moved);
                Value(a.mIndex->Move(a,{q.x,q.z}));
            }
        } else a.SetPosition({q.x,0,q.z},true);
    }
    void Show(U i) {
        auto& a=agents[i];
        Value(Pack({a.mIndexCell.x,a.mIndexCell.z}));
        Value(a.mIndexLevel);Value(a.mBucketId);
        for (auto b:a.mNeighborBuckets) Value(b);
        Value(a.mUnknownF0);Value(a.mUnknownF2);Value(Bits(a.mPush.x));Value(Bits(a.mPush.z));
        for (U k=0;k<planes;++k) {
            auto& index=planner.Layer(k);
            Value(&index==a.mIndex);
            Value(index.Mask());
            for (U j=0;j<10;++j) Value(index.Count(j));
        }
    }
    void Query(const Step& q) {
        auto* skip=q.skip<count?agents+q.skip:nullptr;
        auto visit=[](void*,NavigationAgent& a){ Value(a.mTag); };
        planner.Layer(q.plane).Query(skip,{q.x,q.z},q.reach,q.mask,visit,nullptr);
    }
    void Area(const Step& q) {
        std::vector<NavigationAgent*> result;
        auto report=[&](bool ok) {
            Value(ok);Value(U(result.size()));
            for (auto* a:result) Value(a->mTag);
        };
        SCoordsVec2 p{q.x,q.z},size{q.reach,q.radius*.25f};
        report(planner.InCircle(result,p,q.reach));
        report(planner.InRectangle(result,p,size));
        planner.PushAway(p,q.reach,q.padding+.5f,q.mask,(q.op&1)!=0);
        for (auto& a:agents) {
            Value(Bits(a.mCorrection.x));Value(Bits(a.mCorrection.z));
        }
    }
    void Pairs() {
        for (U k=0;k<planes;++k) planner.Layer(k).BeginPairs();
        auto visit=[](void*,NavigationAgent& a,NavigationAgent& b){ Pair(a.mTag,b.mTag); };
        for (auto& a:agents) if (a.mIndex)
            static_cast<NavigationIndex*>(a.mIndex)->Pairs(a,visit,nullptr);
    }
};
} // namespace navindex
int main(int argc,char** argv) { return navindex::Run<navindex::Native>(argc,argv); }
