#include "AiReconDB.h"
#include "EntityIntel.h"
#include "EntitySpatial.h"
#include "GameRules.h"
#include "GridLine.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Moho {
CAiReconDBImpl::CAiReconDBImpl(SimArmy& army,bool fogOfWar)
    : mArmy(&army),mSim(army.GetSim()),mInfluence(army.GetInfluenceMap()),mFogOfWar(fogOfWar) {
    if (!mSim || !mSim->mMap || !mSim->mRules)
        throw std::logic_error("recon database requires simulation terrain and rules");
    mMap=mSim->mMap;
    mNotVisible=mSim->mRules->LookupCategory("NOTVISIBLETORECON");
    mCannotBeCloaked=mSim->mRules->LookupCategory("CANNOTBECLOAKED");
    mCannotBeStealthed=mSim->mRules->LookupCategory("CANNOTBESTEALTHED");

    // Grid construction reads dimensions and borrows the map for its lifetime.
    auto add=[&](EIntel type,int step) {
        mGrids[type-1]=std::make_shared<CIntelGrid>(const_cast<STIMap&>(*mMap),step);
    };
    for (auto type:{INTEL_Radar,INTEL_Sonar,INTEL_Omni,INTEL_RadarStealthField,
                    INTEL_SonarStealthField,INTEL_CloakField}) add(type,4);
    if (fogOfWar) {
        add(INTEL_Vision,2);
        add(INTEL_WaterVision,4);
    }
}

namespace {
bool Covered(const CIntelGrid& g,gpg::Vector3 p) {                            // 0x67aae0
    auto c=IntelCellAt(p,g.Step());
    return unsigned(c.x)<unsigned(g.Width()) && unsigned(c.z)<unsigned(g.Height()) &&
           g.Cell(c.x,c.z)!=0;
}

gpg::Rect2i GridRect(gpg::Rect2i area,int step) {                            // 0x67a9a0
    const float inv=1.f/float(step);
    return {RoundToInt(std::floor(float(area.x0)*inv)),RoundToInt(std::floor(float(area.y0)*inv)),
            RoundToInt(std::ceil(float(area.x1)*inv)),RoundToInt(std::ceil(float(area.y1)*inv))};
}

bool Covered(const CIntelGrid& g,gpg::Rect2i area) {                           // 0x67ab30, 0x682840
    return g.CoversCells(GridRect(area,g.Step()));
}

template<class Query>
bool Active(const CAiReconDBImpl& db,EIntel type,const Query& sample) {
    const auto& grid=db.mGrids[type-1];
    return grid && Covered(*grid,sample);
}

template<class Query>
unsigned ReadGrids(const CAiReconDBImpl& db,Entity* e,const Query& sample,
                   unsigned requested,bool submerged) {                      // 0x6886f0, 0x688930
    unsigned flags=0;
    if (!db.mFogOfWar || !db.mGrids[INTEL_Vision-1] ||
        ((requested&RECON_LOSNow) && Active(db,submerged?INTEL_WaterVision:INTEL_Vision,sample)))
        flags=RECON_LOSNow;
    bool naval=e && (e->AsUnit() || e->AsBlip()) && (e->mVariable.mLayer&(LAYER_Water|LAYER_Sub));
    if ((submerged || naval) && (requested&RECON_Sonar) && Active(db,INTEL_Sonar,sample))
        flags|=RECON_Sonar;
    if (!submerged && (requested&RECON_Radar) && Active(db,INTEL_Radar,sample))
        flags|=RECON_Radar;
    if ((requested&RECON_Omni) && Active(db,INTEL_Omni,sample)) flags|=RECON_Omni;
    return flags;
}

template<class Query>
unsigned Hide(const CAiReconDBImpl& db,Entity* e,const Query& sample,unsigned flags) {
    if (!flags || (flags&RECON_Omni)) return flags;                          // 0x6887f0, 0x688a70
    auto* unit=e ? e->AsUnit():nullptr;
    auto* bp=unit ? unit->GetUnitBlueprint():nullptr;
    auto* intel=unit && unit->mSpatial ? unit->mSpatial->intel:nullptr;
    const bool cloak=!bp || !db.mCannotBeCloaked.mSet.Contains(unsigned(bp->mBlueprintOrdinal));
    const bool stealth=!bp || !db.mCannotBeStealthed.mSet.Contains(unsigned(bp->mBlueprintOrdinal));
    if (stealth && Active(db,INTEL_RadarStealthField,sample)) flags&=~RECON_Radar;
    if (stealth && Active(db,INTEL_SonarStealthField,sample)) flags&=~RECON_Sonar;
    if (cloak && ((intel && intel->Enabled(INTEL_Cloak)) || Active(db,INTEL_CloakField,sample)))
        flags&=~RECON_LOSNow;
    if (intel && !(flags&RECON_LOSNow) && stealth) {
        if (intel->Enabled(INTEL_RadarStealth)) flags&=~RECON_Radar;
        if (intel->Enabled(INTEL_SonarStealth)) flags&=~RECON_Sonar;
    }
    return flags;
}

template<class Query>
unsigned Shared(const CAiReconDBImpl& db,Entity* e,const Query& sample,unsigned mask,bool submerged) {
    auto result=ReadGrids(db,e,sample,mask,submerged);                         // 0x686990, 0x686ab0
    // The sharing check is directional. It consults each potential donor's
    // alliance set, then applies the viewer's stealth fields to the union.
    auto* sim=db.mSim ? db.mSim : (db.mArmy ? db.mArmy->GetSim():nullptr);
    if (sim && db.mArmy) {
        for (auto* ally:sim->mArmies) {
            if (!ally || !ally->IsAlly(db.mArmy->mConstant.mIndex)) continue;
            if (auto* other=dynamic_cast<const CAiReconDBImpl*>(ally->GetRecon()))
                result|=ReadGrids(*other,e,sample,mask,submerged);
        }
    }
    return Hide(db,e,sample,result);
}

bool BelowWater(const CAiReconDBImpl& db,const Entity* e,float y) {
    if (e) return e->mVariable.mLayer==LAYER_Seabed || e->mVariable.mLayer==LAYER_Sub;
    return y<(db.mMap?db.mMap->WaterElevation():-10000.f);
}
} // namespace

unsigned CAiReconDBImpl::Visibility(gpg::Vector3 position,unsigned mask) const {
    return VisibilityFor(nullptr,position,mask);
}

unsigned CAiReconDBImpl::Visibility(gpg::Rect2i area,float y,unsigned mask) const {
    return VisibilityFor(nullptr,area,y,mask);
}

unsigned CAiReconDBImpl::VisibilityFor(Entity* object,gpg::Vector3 position,unsigned mask) const {
    if (object && mArmy && mArmy->IsAlly(object->ArmyIndex())) return mask;
    return Shared(*this,object,position,mask,BelowWater(*this,object,position.y));
}

unsigned CAiReconDBImpl::VisibilityFor(Entity* object,gpg::Rect2i area,float y,unsigned mask) const {
    if (object && mArmy) {
        if (mMap && !WithinMap(*mMap,object->mVariable.mTransform28.position,0,mArmy->Flag194())) return 0;
        if (mArmy->IsAlly(object->ArmyIndex())) return mask;
    }
    return Shared(*this,object,area,mask,BelowWater(*this,object,y));
}

bool VisibleToArmy(const Entity& e,SimArmy* army) {
    if (e.mArmy==army) return true;
    auto* recon=army ? army->GetRecon():nullptr;
    return recon && recon->Visibility(e.mVariable.mTransform28.position,RECON_LOSNow)!=0;
}
} // namespace Moho