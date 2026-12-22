#include "NavigationIndex.h"
#include "NavigationOrder.h"
#include "NavigationGoal.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
NavigationAgent& Owner(gpg::DListNode* p) {
    return *static_cast<NavigationLink*>(p)->agent;
}

// A query expands the radius by the cell width at each occupied level.
// The original loops over X first, then Z, and visits both endpoints.
template<class Visitor>
void Range(unsigned level,SCoordsVec2 p,float radius,Visitor visit) {
    float size=float(1u<<level),scale=1.f/size;
    float d=(size+radius)+.001f;
    auto x0=std::floor((p.x-d)*scale),x1=std::ceil((d+p.x)*scale);
    auto z0=std::floor((p.z-d)*scale),z1=std::ceil((d+p.z)*scale);
    if (!(x0<=x1 && z0<=z1 && x0>=-0x1p31f && x1<0x1p31f &&
          z0>=-0x1p31f && z1<0x1p31f)) return;
    for (int x=int(x0);x<=int(x1);++x)
        for (int z=int(z0);z<=int(z1);++z)
            visit(NavigationIndex::Bucket(x,z,level));
}

template<class F>
void Each(gpg::DListNode& head,F f) {
    for (auto* node=head.mNext;node!=&head;node=node->mNext) f(Owner(node));
}
} // namespace

NavigationIndex::NavigationIndex() : mHeads(Buckets),mSeen(Buckets) {}

NavigationIndex::~NavigationIndex() {
    while (!mBindings.Empty()) Detach(Owner(mBindings.mNext));
}

std::uint16_t NavigationIndex::Bucket(int x,int z,unsigned level) {
    auto key=0u-unsigned(x)*0x72594cbdu-unsigned(z)*0x27e9c7bfu-level*0x34e54ce1u;
    return std::uint16_t(key&(Buckets-1));
}

void NavigationIndex::Attach(NavigationAgent& a) {
    if (a.mIndex==this && a.mBucketId!=0xffff) return;
    float diameter=a.IndexRadius()*2.f+.001f;
    unsigned level=0;
    while (level<Levels && diameter>float(1u<<level)) ++level;
    if (level>=Levels) throw std::out_of_range("agent exceeds navigation index size");
    if (a.mIndex) a.mIndex->Detach(a);
    a.mIndex=this;
    a.mBinding.MoveToTailOf(&mBindings);
    a.mIndexLevel=std::uint16_t(level);
    ++mCounts[level];
    mMask|=1u<<level;
    Move(a,{gpg::LoadX87(a.mPosition.x),gpg::LoadX87(a.mPosition.z)});
}

bool NavigationIndex::Move(NavigationAgent& a,SCoordsVec2 p) {
    unsigned level=a.mIndexLevel;
    if (a.mIndex!=this || level>=Levels) return false;
    float scale=1.f/float(1u<<level);
    auto cell=TruncatedCell({p.x*scale,0,p.z*scale});
    if (cell.x==a.mIndexCell.x && cell.z==a.mIndexCell.z) return false;
    a.mIndexCell=cell;
    auto id=Bucket(cell.x,cell.z,level);
    if (a.mBucketId!=id) {
        a.mBucket.MoveToTailOf(&mHeads[id]);
        a.mBucketId=id;
    }
    a.mNeighborBuckets[0]=Bucket(cell.x+1,cell.z,level);
    a.mNeighborBuckets[1]=Bucket(cell.x+1,cell.z-1,level);
    a.mNeighborBuckets[2]=Bucket(cell.x,cell.z-1,level);
    a.mNeighborBuckets[3]=Bucket(cell.x-1,cell.z-1,level);
    return true;
}

void NavigationIndex::Detach(NavigationAgent& a) noexcept {
    if (a.mIndex!=this) return;
    if (a.mIndexLevel<Levels && !--mCounts[a.mIndexLevel])
        mMask&=~(1u<<a.mIndexLevel);
    a.mBucket.Unlink();
    a.mBinding.Unlink();
    a.mIndexCell={-1,-1};
    a.mIndexLevel=a.mBucketId=0xffff;
    a.mIndex=nullptr;
}

void NavigationIndex::Query(NavigationAgent* skip,SCoordsVec2 center,float radius,
                            unsigned mask,VisitOne visit,void* ctx) {
    ++mEpoch;
    unsigned active=mMask;
    for (unsigned l=0;active && l<Levels;++l,active>>=1) {
        if (!(active&1)) continue;
        Range(l,center,radius,[&](auto id) {
            if (mSeen[id]==mEpoch) return;
            mSeen[id]=mEpoch;
            Each(mHeads[id],[&](NavigationAgent& agent) {
                if ((agent.mIndexMask&mask) && &agent!=skip) visit(ctx,agent);
            });
        });
    }
}

void NavigationIndex::Pairs(NavigationAgent& a,VisitPair visit,void* ctx) {
    if (a.mIndex!=this || a.mBucketId==0xffff) return;
    auto id=a.mBucketId;
    if (mSeen[id]!=mEpoch) {
        mSeen[id]=mEpoch;
        auto* head=&mHeads[id];
        for (auto* x=head->mNext;x!=head;x=x->mNext)
            for (auto* z=x->mNext;z!=head;z=z->mNext)
                visit(ctx,Owner(x),Owner(z));
    }
    auto emit=[&](NavigationAgent& other) { visit(ctx,a,other); };
    for (auto next:a.mNeighborBuckets) Each(mHeads[next],emit);
    auto pos=SCoordsVec2{gpg::LoadX87(a.mPosition.x),gpg::LoadX87(a.mPosition.z)};
    unsigned level=a.mIndexLevel+1;
    for (auto active=mMask>>level;active && level<Levels;++level,active>>=1) {
        if (!(active&1)) continue;
        Range(level,pos,a.IndexRadius(),[&](auto next) {
            if (next!=id) Each(mHeads[next],emit);
        });
    }
}

NavigationIndex& NavigationPlanner::Layer(unsigned layer) {
    auto& index=mLayers.at(layer);
    if (!index) index=std::make_unique<NavigationIndex>();
    return *index;
}

void NavigationPlanner::ChangeAgentLayer(NavigationAgent& a,unsigned layer) {
    if (layer==255) {
        if (a.mIndex && a.mBucketId==0xffff)
            a.mIndex->Attach(a);
        return;
    }
    Layer(layer).Attach(a);
}

void NavigationPlanner::Unregister(NavigationAgent& a) {
    if (a.mBucketId==0xffff) return;
    if (a.mIndex) a.mIndex->Detach(a);
    a.mUnknownF0=0;
    if (a.mUnknownF2) {
        a.mUnknownF2=0;
        a.mPush={};
    }
}

namespace {
using Agents=std::vector<NavigationAgent*>;
void Collect(void* context,NavigationAgent& a) {
    detail::AppendAgent(*static_cast<Agents*>(context),&a);
}
float Square(SCoordsVec2 v) { return v.z*v.z+v.x*v.x; }
SCoordsVec2 Offset(const NavigationAgent& a,SCoordsVec2 p) {
    return {a.mPosition.x-p.x,a.mPosition.z-p.z};
}
} // namespace

void NavigationPlanner::PushAway(SCoordsVec2 p,float radius,float strength,
                                 unsigned mask,bool falloff) {
    Agents found;
    for (auto& layer:mLayers) {
        found.clear();
        if (layer) layer->Query(nullptr,p,radius,mask,Collect,&found);
        // Both push paths stop at the first empty layer, even if later
        // layers would contain candidates.
        if (found.empty()) break;
        for (auto* a:found) {
            auto d=Offset(*a,p);
            float sq=Square(d);
            if (!(sq>.001f) || (falloff && !(radius*radius>sq))) continue;
            float len=std::sqrt(sq);
            float inv=1.f/len;
            float f=falloff ? (1.f-len/radius)*strength : strength;
            a->mCorrection.x+=(d.x*inv)*f;
            a->mCorrection.z+=(d.z*inv)*f;
        }
    }
}

bool NavigationPlanner::InCircle(Agents& result,SCoordsVec2 p,float radius) {
    result.clear();
    Agents found;
    for (auto& layer:mLayers) if (layer) {
        found.clear();
        layer->Query(nullptr,p,radius,~0u,Collect,&found);
        for (auto* a:found)
            if (Square(Offset(*a,p))<radius*radius) detail::AppendAgent(result,a);
    }
    return !result.empty();
}

bool NavigationPlanner::InRectangle(Agents& result,SCoordsVec2 origin,SCoordsVec2 size) {
    result.clear();
    float extent=((size.z>size.x ? size.z:size.x)+1.f)*.5f;
    SCoordsVec2 center{origin.x+extent,origin.z+extent};
    SCoordsVec2 end{origin.x+size.x,origin.z+size.z};
    Agents found;
    for (auto& layer:mLayers) if (layer) {
        found.clear();
        layer->Query(nullptr,center,extent,~0u,Collect,&found);
        for (auto* a:found) {
            auto& v=a->mPosition;
            if (origin.x>v.x || v.x>end.x || origin.z>v.z || v.z>end.z) continue;
            detail::AppendAgent(result,a);
        }
    }
    return !result.empty();
}
} // namespace Moho
