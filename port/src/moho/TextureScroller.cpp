#include "TextureScroller.h"
#include "BoundsTree.h"
#include "EntitySpatial.h"
#include "GridLine.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
// Original vectors allocate 44-byte SScroller slots.
constexpr std::size_t maxScrollers=0xffffffffu/44;
float* Channel(Entity& e,unsigned index,EUVRType axis) {
    auto& devices=e.mVariable.mUVManipulators;
    if (devices.size()<=index) devices.resize(std::size_t(index)+1,{});
    const unsigned channel=static_cast<unsigned char>(axis)-1u;
    return channel<3 ? devices[index].mValues+channel : nullptr;
}

gpg::Vector3 OffsetPoint(const VTransform& pose,float offset) {
    auto& q=pose.rotation;
    auto& p=pose.position;
    return {p.x+(1.f-(q.z*q.z+q.y*q.y)*2.f)*offset,
            p.y+(q.y*q.x+q.z*q.w)*2.f*offset,
            p.z+(q.z*q.x-q.y*q.w)*2.f*offset};
}
gpg::Vector3 Forward(const Quaternionf& q) {
    return {(q.y*q.w+q.z*q.x)*2.f,
            (q.z*q.y-q.x*q.w)*2.f,
            1.f-(q.x*q.x+q.y*q.y)*2.f};
}
float Travel(const VTransform& current,const VTransform& previous,float offset) {
    auto p=OffsetPoint(current,offset);
    auto q=OffsetPoint(previous,offset);
    auto a=Forward(current.rotation);
    auto b=Forward(previous.rotation);
    // 0x8adfb0 accumulates Z, Y, X in single precision.
    return ((a.z+b.z)*.5f)*(p.z-q.z)+((a.y+b.y)*.5f)*(p.y-q.y)+((a.x+b.x)*.5f)*(p.x-q.x);
}
} // namespace

void SetUV(Entity& e,unsigned index,EUVRType axis,float value) {
    if (auto* p=Channel(e,index,axis)) { p[0]=p[3];p[3]=value; }
}
void AddUV(Entity& e,unsigned index,EUVRType axis,float amount) {
    if (auto* p=Channel(e,index,axis)) { p[0]=p[3];p[3]+=amount; }
}
void SetPreviousUV(Entity& e,unsigned index,EUVRType axis,float value) {
    if (auto* p=Channel(e,index,axis)) p[0]=value;
}
void RestoreUV(Entity& e,unsigned index,EUVRType axis) {
    if (auto* p=Channel(e,index,axis)) p[3]=p[0];
}

void SetTextureScroller(Entity& e,const SScroller& record) {
    if (!e.mSpatial) e.mSpatial=std::make_unique<EntitySpatialState>();
    auto& scroller=e.mSpatial->scroller;
    if (!scroller) scroller=std::make_unique<CTextureScroller>(&e);
    e.mPreTick=scroller.get();
    scroller->Add(record);
}

void RemoveTextureScroller(Entity& e,unsigned index) {
    if (!e.mSpatial || !e.mSpatial->scroller) return;
    auto& uv=e.mVariable.mUVManipulators;
    if (uv.size()<=index) uv.resize(std::size_t(index)+1,{});
    uv[index]={};
    e.mSpatial->scroller->Remove(index);
}

void CTextureScroller::Remove(unsigned index) {
    auto it=std::find_if(mScrollers.begin(),mScrollers.end(),
                         [index](const SScroller& s) { return s.mIndex==index; });
    if (it!=mScrollers.end()) mScrollers.erase(it);
}

void CTextureScroller::Reserve(std::size_t count) {
    if (count>maxScrollers) throw std::length_error("vector<T> too long");      // 0x765070
    mScrollers.reserve(count);
}
void CTextureScroller::Add(SScroller s) {
    Remove(s.mIndex);
    if (mScrollers.size()==mScrollers.capacity()) {                             // 0x8aecc0
        const auto next=mScrollers.size()+1;
        const auto growth=mScrollers.capacity()+mScrollers.capacity()/2;
        Reserve(growth>maxScrollers ? next : std::max(next,growth));
    }
    mScrollers.push_back(s);
}

void CTextureScroller::Tick() {
    for (auto& s:mScrollers) {
        switch (s.mType) {
        case SCROLLTYPE_None:
            return;
        case SCROLLTYPE_PingPong: {
            // The original decrements twice per invocation, then stops
            // processing the list even if neither pass changed the value.
            bool changed=false;
            for (int pass=0;pass<2;++pass) {
                s.mTicks=int(unsigned(s.mTicks)-1u);
                if (s.mTicks>0) continue;
                s.mActive=!s.mActive;
                s.mTicks=FloorToInt((s.mActive?s.mInterval:s.mOtherInterval)*10.f);
                changed=true;
            }
            if (changed) SetPreviousUV(*mEntity,s.mIndex,s.mAxis,s.mActive?s.mValue:s.mOtherValue);
            return;
        }
        case SCROLLTYPE_Manual:
            AddUV(*mEntity,s.mIndex,s.mAxis,s.mInterval);
            break;
        case SCROLLTYPE_MotionDerived: {
            auto& current=mEntity->mVariable.mTransform28;
            auto& previous=mEntity->mVariable.mTransform44;
            if (draw::CompareVectorBytes(current.position,previous.position))
                AddUV(*mEntity,s.mIndex,s.mAxis,Travel(current,previous,s.mOffset)*s.mScale);
            break;
        }
        default: break;
        }
    }
}
} // namespace Moho
