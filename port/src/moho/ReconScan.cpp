#include "AiReconDB.h"
#include "EntityDB.h"
#include "EntityIntel.h"
#include "EntitySpatial.h"
#include "GridLine.h"
#include "InfluenceMap.h"
#include "IntelGrid.h"
#include "ReconBlip.h"
#include "ReconDetection.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cmath>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Iter=ReconBlipMap::iterator;
void RebuildList(CAiReconDBImpl& db) {
    db.mOrdered.clear();
    for (auto& entry:db.mBlips) db.mOrdered.push_back(entry.second);
    db.mOrdered.insert(db.mOrdered.end(),db.mPending.begin(),db.mPending.end());
}

void OnDetectedBy(Unit& unit,unsigned index) {                                // 0x686720
    ScopedWeakPtr<Entity> guard(&unit);
    auto method=unit.Get("OnDetectedBy");
    auto* L=method.State();
    if (!L || !guard.Get()) return;
    int top=lua_gettop(L);
    if (method.Push() && lua_toboolean(L,-1) && unit.Table().Push()) {
        lua_pushnumber(L,float(index+1));
        lua_pcall(L,2,0,0);
    }
    lua_settop(L,top);
}

void Discover(CAiReconDBImpl& db,const std::vector<ReconDetection>& requests) {      // 0x67d7c0
    const unsigned viewer=db.mArmy->mConstant.mIndex;
    for (auto request:requests) {
        auto& source=*request.unit;
        auto& blip=db.Acquire(source,request.fake);
        db.UpdateBlip(blip,source,request.flags);
        db.mBlips.emplace(SReconKey(source),&blip);
        if (!blip.mAttachedMobile && !blip.mPerArmy.at(viewer).mDead && db.mInfluence)
            db.mInfluence->Insert(blip.mConstant.mEntity,blip.mVariable.mTransform28.position,
                                 *static_cast<RUnitBlueprint*>(blip.mConstant.mBlueprint));
        OnDetectedBy(source,viewer);
    }
}

void Reconcile(CAiReconDBImpl& db,Iter first,Iter last,Unit& unit,unsigned flags,
               std::vector<ReconDetection>& requests) {                            // 0x67efb0
    auto* intel=unit.mSpatial ? unit.mSpatial->intel:nullptr;
    unsigned wanted=intel && intel->Enabled(INTEL_Jammer) ? unit.GetUnitBlueprint()->mIntel.mJammerBlips:0;
    while (first!=last) {
        auto& blip=*first->second;
        if (blip.IsFake() && !wanted) {
            first=db.mBlips.erase(first);
            db.ClearBlip(blip);
        } else {
            if (blip.IsFake()) --wanted;
            db.UpdateBlip(blip,unit,flags);
            ++first;
        }
    }
    for (unsigned i=0;i<wanted;++i) requests.push_back({&unit,true,flags});
}

void Lose(CAiReconDBImpl& db,Iter first,Iter last) {                           // 0x67f250
    for (auto it=first;it!=last;++it) db.ClearBlip(*it->second);
    db.mBlips.erase(first,last);
}

unsigned Senses(CAiReconDBImpl& db,Unit& unit) {
    const auto& p=unit.GetPosition();
    if (unit.HasUnitMotion()) return db.VisibilityFor(&unit,p,RECON_AnySense);
    auto bounds=unit.GetUnitBlueprint()->SkirtBounds({p.x,p.z});
    gpg::Rect2i area{RoundToInt(std::floor(bounds.x0)),RoundToInt(std::floor(bounds.y0)),
                     RoundToInt(std::ceil(bounds.x1)),RoundToInt(std::ceil(bounds.y1))};
    return db.VisibilityFor(&unit,area,p.y,RECON_AnySense);
}

bool Visible(CAiReconDBImpl& db,ReconBlip& blip) {
    return (blip.mArmy && blip.mArmy->IsAlly(db.mArmy->mConstant.mIndex)) ||
           db.VisibilityFor(&blip,blip.mPendingCoords.position,RECON_LOSNow);
}

void Prune(CAiReconDBImpl& db) {
    auto& sim=*db.mSim;
    const unsigned viewer=db.mArmy->mConstant.mIndex;
    for (auto it=db.mPending.begin();it!=db.mPending.end();) {
        auto& blip=**it;
        if (!Visible(db,blip)) { ++it; continue; }
        auto id=blip.mConstant.mEntity;
        SIM_Log(sim,"  orphan 0x%08x confirmed dead\n",id.value);
        const unsigned marker=2;
        sim.mSync.Update(&marker,4);
        sim.mSync.Update(&id.value,4);
        it=db.mPending.erase(it);
        if (db.mInfluence) db.mInfluence->Remove(id);
        db.ClearBlip(blip);
    }
    for (auto it=db.mBlips.begin();it!=db.mBlips.end();) {
        auto& blip=*it->second;
        auto* source=it->first.mSource.Get();
        if (source && !source->mUnknown1A1) {
            if (Visible(db,blip) && db.mInfluence) db.mInfluence->Remove(blip.mConstant.mEntity);
            ++it;
            continue;
        }
        it=db.mBlips.erase(it);
        if (!blip.mSourceMobile) {
            if (!Visible(db,blip)) {
                blip.mPerArmy.at(viewer).mFlags|=RECON_MaybeDead;
                db.mPending.push_back(&blip);
                continue;
            }
            if (db.mInfluence) db.mInfluence->Remove(blip.mConstant.mEntity);
        }
        db.ClearBlip(blip);
    }
}
} // namespace

void CAiReconDBImpl::Tick(unsigned ticks) {                                   // 0x67d9d0
    if (!mArmy || !mSim || !mSim->mEntities)
        throw std::logic_error("recon scan requires army and entity database");
    const auto& army=mArmy->mConstant;
    SIM_Log(*mSim,"ReconTick for army %d: %s [%s]\n",int(army.mIndex),
            army.mPlayerName.c_str(),army.mArmyName.c_str());
    Prune(*this);
    std::vector<ReconDetection> requests;
    for (auto& entry:mSim->mEntities->Units()) {
        auto* source=entry.second ? entry.second->AsUnit():nullptr;
        if (!source || source->IsDestroyed() || source->mArmy==mArmy) continue;
        auto* bp=source->GetUnitBlueprint();
        if (!bp || mNotVisible.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) continue;
        unsigned flags=Senses(*this,*source);
        auto [first,last]=mBlips.equal_range(source->GetId().value);
        if (first==last) {
            // The first detection queues only the real contact. Jammer
            // echoes are requested on the next scan of this source.
            if (flags) requests.push_back({source,false,flags});
        } else if (!flags && (!first->second->Flag4(army.mIndex) || source->HasUnitMotion())) {
            Lose(*this,first,last);
        } else {
            Reconcile(*this,first,last,*source,flags,requests);
        }
    }
    Discover(*this,requests);
    RebuildList(*this);
    if (unsigned(sDebugArmy)==army.mIndex)
        gpg::LOG_Printf("BlipMap: %i, Orphans: %i, BlipList: %i",
                        int(mBlips.size()),int(mPending.size()),int(mOrdered.size()));
    const unsigned marker=3;
    mSim->mSync.Update(&marker,4);
    gpg::MD5Digest digest;
    mSim->mSync.Final(digest.data());
    SIM_Log(*mSim,"      %s\n",gpg::MD5Context::Hex(digest.data()).c_str());
    for (auto& grid:mGrids) if (grid) grid->Advance(int(ticks));
}

void CAiReconDBImpl::ClearAll() {                                             // 0x67cfe0
    for (auto* blip:mPending) ClearBlip(*blip);
    mPending.clear();
    Lose(*this,mBlips.begin(),mBlips.end());
    mOrdered.clear();
}

void CAiReconDBImpl::ClearArea(gpg::Rect2i area) {                             // 0x67d240
    auto inside=[&](const ReconBlip* blip) {
        if (!blip) return false;
        const auto& p=blip->mVariable.mTransform28.position;
        return !(p.x<area.x0 || area.x1<p.x || p.z<area.y0 || area.y1<p.z);
    };
    for (auto it=mPending.begin();it!=mPending.end();) {
        auto* blip=*it;
        if (!inside(blip)) { ++it; continue; }
        it=mPending.erase(it);
        ClearBlip(*blip);
    }
    for (auto it=mBlips.begin();it!=mBlips.end();) {
        auto* blip=it->second;
        if (!inside(blip) || !blip->mSource.Get()) { ++it; continue; }
        it=mBlips.erase(it);
        ClearBlip(*blip);
    }
    RebuildList(*this);
}
} // namespace Moho
