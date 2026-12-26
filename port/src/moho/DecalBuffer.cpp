#include "DecalBuffer.h"
#include "AiReconDB.h"
#include "BlueprintType.h"
#include "InstanceCounter.h"
#include "LuaFactory.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter counter{"class Moho::CDecalHandle"};

gpg::Vector3 Copy(const gpg::Vector3& v) {
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}
int ToInteger(float value) {
    if (!(value>=-0x1p31f && value<0x1p31f)) return std::numeric_limits<int>::min();
    return int(value);
}
SimArmy* Owner(const Sim& sim,unsigned index) {
    return index<sim.mArmies.size()?sim.mArmies[index]:nullptr;
}
} // namespace

SDecalInfo::SDecalInfo(const SDecalInfo& src)
    : mPosition(Copy(src.mPosition)),mSize(Copy(src.mSize)),mRotation(Copy(src.mRotation)),
      mTextures(src.mTextures),mLimitedVisibility(src.mLimitedVisibility),
      mLodParam(gpg::LoadX87(src.mLodParam)),mExpires(src.mExpires),mType(src.mType),
      mId(src.mId),mArmy(src.mArmy),mSortOrder(src.mSortOrder) {}

gpg::Rect2f SDecalInfo::Bounds() const {
    float sine,cosine;
    gpg::SinCos(mRotation.y,sine,cosine);
    float x=mSize.x*cosine,z=mSize.x*sine,dx=-(mSize.z*sine),dz=mSize.z*cosine;
    float farX=dx+x,farZ=z+dz;
    return {mPosition.x+std::min({farX,dx,x,0.f}),
            mPosition.z+std::min({farZ,dz,z,0.f}),
            mPosition.x+std::max({0.f,x,dx,farX}),
            mPosition.z+std::max({0.f,z,dz,farZ})};
}

bool SDecalInfo::VisibleTo(const SimArmy& owner,const SimArmy& viewer) const {
    if (owner.IsAlly(viewer.mConstant.mIndex)) return true;
    auto b=Bounds();
    gpg::Rect2i area{ToInteger(std::floor(b.x0)),ToInteger(std::floor(b.y0)),
                     ToInteger(std::ceil(b.x1)),ToInteger(std::ceil(b.y1))};
    auto* recon=viewer.GetRecon();
    if (!recon) throw std::logic_error("decal visibility requires a viewer recon database");
    return recon->Visibility(area,mPosition.y,8)!=0;
}

gpg::RType* CDecalHandle::GetClass() const { return gpg::RTYPE_Of<CDecalHandle>(); }
gpg::RRef CDecalHandle::GetDerivedObjectRef() { return {this,GetClass()}; }
void CDecalHandle::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static BlueprintType<CDecalHandle> type("CDecalHandle",".?AVCDecalHandle@Moho@@",
        [](BlueprintType<CDecalHandle>& t) { t.Defaults();t.Base<CScriptObject>(); });
}
LuaMetatableFactory& CDecalHandle::Factory() {
    static LuaMetatableFactory factory{LuaSaveSlot::Decal};
    return factory;
}
int CDecalHandle::InstanceCount() { return counter.Update(0); }
CDecalHandle::CDecalHandle() { counter.Update(1); }
CDecalHandle::CDecalHandle(lua_State* L,unsigned id,const SDecalInfo& info,int tick)
    : CScriptObject(Factory().Get(L)),mInfo(info),mCreatedAt(tick) {
    counter.Update(1);
    mInfo.mId=id;
}
CDecalHandle::~CDecalHandle() {
    counter.Update(-1);
    Unlink();
}

CDecalBuffer::~CDecalBuffer() {
    while (!mHandles.Empty()) delete static_cast<CDecalHandle*>(mHandles.mNext);
}

CDecalHandle* CDecalBuffer::Add(const SDecalInfo& info) {
    if (!mSim || !mSim->mLua) throw std::logic_error("decal creation requires a script state");
    auto guard=std::make_unique<CDecalHandle>(mSim->mLua,mIds.Allocate(),info,mSim->mTick);
    auto& item=*guard;
    item.MoveToTailOf(&mHandles);
    auto& armies=mSim->mArmies;
    auto* owner=Owner(*mSim,info.mArmy);
    if (owner && info.mLimitedVisibility) {
        for (unsigned i=0;i<armies.size();++i) {
            if (!owner->IsAlly(i)) {
                auto* recon=owner->GetRecon();
                if (!recon) throw std::logic_error("decal creation requires an owner recon database");
                if (recon->FogOfWar()) continue;
            }
            item.Reveal(i);
        }
    } else {
        for (unsigned i=0;i<armies.size();++i) {
            if (item.Visible(i) || armies[i]->mConstant.mCivilian) continue;
            if (owner && !info.VisibleTo(*owner,*armies[i])) continue;
            // Initial propagation begins at i. The later per-tick scan
            // starts at zero and uses each army's stored index.
            for (unsigned j=i;j<armies.size();++j)
                if (armies[j]->IsAlly(i)) item.Reveal(j);
        }
    }
    if (info.mExpires) mExpires[info.mExpires].insert(&item);
    return guard.release();
}

void CDecalBuffer::Remove(CDecalHandle& item) {
    if (item.mPublished && !item.mInfo.mExpires) mRemoved.push_back(item.mInfo.mId);
    mIds.Release(item.mInfo.mId);
    delete &item;
}

void CDecalBuffer::Destroy(CDecalHandle* item) {
    if (!item) return;
    if (item->mInfo.mExpires) mExpires[item->mInfo.mExpires].erase(item);
    Remove(*item);
}

void CDecalBuffer::Update() {
    if (!mSim) throw std::logic_error("decal update requires a simulation");
    int tick=mSim->mTick;
    while (!mExpires.empty() && mExpires.begin()->first<=unsigned(tick)) {
        auto current=mExpires.extract(mExpires.begin());
        for (auto* item:current.mapped()) if (item) Remove(*item);
    }
    auto& armies=mSim->mArmies;
    auto focus=mSim->mPreviousFocusArmy;
    if (armies.empty()) throw std::logic_error("decal update requires a simulation army");
    unsigned index=unsigned(tick)%armies.size();
    auto& viewer=*armies[index];
    if (!viewer.mConstant.mCivilian) {
        for (auto* p=mHandles.mNext;p!=&mHandles;p=p->mNext) {
            auto& item=*static_cast<CDecalHandle*>(p);
            auto& info=item.mInfo;
            if (!item.Visible(index) && (!info.mLimitedVisibility ||
                (info.mExpires && int(unsigned(item.mCreatedAt)+10)>tick))) {
                auto* owner=Owner(*mSim,info.mArmy);
                if (!owner || info.VisibleTo(*owner,viewer)) {
                    for (auto* army:armies)
                        if (army->IsAlly(index)) item.Reveal(army->mConstant.mIndex);
                }
            }
            if (focus!=~0u && !item.Visible(focus)) {
                if (item.mPublished) {
                    mRemoved.push_back(info.mId);
                    item.mPublished=false;
                }
            } else if (!item.mPublished) {
                if (mAdded.size()==mAdded.capacity())
                    mAdded.reserve(SimVectorAppendCapacity<0x90>(mAdded.size())); // 0x8b3500
                mAdded.push_back(info);
                item.mPublished=true;
            }
        }
    }
    mIds.Update();
}

void CDecalBuffer::Exchange(std::vector<SDecalInfo>& added,std::vector<unsigned>& removed) {
    mAdded.swap(added);
    mRemoved.swap(removed);
}
} // namespace Moho
