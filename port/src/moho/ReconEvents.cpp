#include "AiReconDB.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "InfluenceMap.h"
#include "NavigationGoal.h"
#include "ReconBlip.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
// 0x6864b0 and 0x688490 protect the brain while fetching the method. They
// restore the stack and catch Lua errors before notifying the event manager.
void IntelChange(CAiBrain& brain,ReconBlip& blip,const std::string& name,bool enabled) {
    ScopedWeakPtr<CScriptObject> alive(&brain);
    auto callback=brain.Get("OnIntelChange");
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && brain.Table().Push()) {
        if (!blip.Table().PushArgument(L).State()) lua_pushnil(L);
        lua_pushlstring(L,name.data(),name.size());
        lua_pushboolean(L,enabled);
        lua_pcall(L,4,0,0);
    }
    lua_settop(L,top);
}

void Notify(SimArmy& army,ReconBlip& blip,unsigned flags,EReconFlags mask) {    // 0x67d4f0
    // 0x6882f0 and 0x4d0e40 use the enum's reflected spelling.
    ECON_RegisterReflection();
    auto* type=gpg::RTYPE_Of<EReconFlags>();
    auto name=type->GetLexical({&mask,type});
    if (auto* brain=army.GetBrain()) IntelChange(*brain,blip,name,(flags&mask)!=0);
    if (auto* brain=army.GetBrain())
        if (auto* manager=brain->GetStrategicManager())
            manager->mEvents->EnemyUnitSighting(blip);
}

void Changes(SimArmy& army,ReconBlip& blip,unsigned oldFlags,unsigned flags) {  // 0x67d5e0
    const unsigned changed=oldFlags^flags;
    for (auto mask:{RECON_LOSNow,RECON_Radar,RECON_Sonar,RECON_Omni})
        if (changed&mask) Notify(army,blip,flags,mask);
}

bool ExposeFake(SimArmy& viewer,Unit& source,const gpg::Vector3& position,unsigned flags) {
    if ((flags&RECON_Omni) || viewer.AllianceTo(source.mArmy)==ALLIANCE_Ally) return true;
    auto* foot=source.GetFootprint();
    auto* map=source.mSim ? source.mSim->mMap:nullptr;
    if (!foot || !map) throw std::logic_error("jammer contact requires a footprint and map");
    return !WithinMap(*map,position,float(std::max(foot->mSizeX,foot->mSizeZ)),viewer.Flag194());
}
} // namespace

void CAiReconDBImpl::UpdateBlip(ReconBlip& blip,Unit& unit,unsigned flags) {   // 0x67ecc0
    auto& sim=*mArmy->GetSim();
    const auto id=blip.mConstant.mEntity;
    SIM_Log(sim,"  UpdateBlip(blip=0x%08x):\n",id.value);
    const unsigned marker=4;
    sim.mSync.Update(&marker,4);
    sim.mSync.Update(&id.value,4);

    auto& info=blip.mPerArmy.at(mArmy->mConstant.mIndex);
    const unsigned previous=info.mFlags;
    const auto& position=blip.mVariable.mTransform28.position;
    if (blip.IsFake()) flags=VisibilityFor(&unit,position,RECON_AnySense);
    flags|=previous&(RECON_LOSEver|RECON_KnownFake);
    SIM_Log(sim,"    newflags=0x%08x\n",flags);
    sim.mSync.Update(&flags,4);

    if (flags&RECON_LOSNow) {
        flags|=RECON_LOSEver;
        if (blip.IsFake()) flags|=RECON_KnownFake;
    }
    if (blip.IsFake() && ExposeFake(*mArmy,unit,position,flags)) flags|=RECON_KnownFake;
    info.mFlags=flags;
    blip.RefreshIntel(*this,unit);
    SIM_Log(sim,"    mReconFlags=0x%08x [second]\n",info.mFlags);
    sim.mSync.Update(&info.mFlags,4);

    blip.mAttachedMobile=unit.mParent.Get() && unit.HasUnitMotion();
    blip.mUnitVariable.mFlags68[2]=blip.mAttachedMobile;
    if (!blip.mAttachedMobile && !info.mDead && mInfluence)
        mInfluence->Refresh(id,position,*static_cast<RUnitBlueprint*>(blip.mConstant.mBlueprint));
    Changes(*mArmy,blip,previous,flags);
}

void CAiReconDBImpl::ClearBlip(ReconBlip& blip) {                              // 0x67f220
    auto& info=blip.mPerArmy.at(mArmy->mConstant.mIndex);
    Changes(*mArmy,blip,info.mFlags,0);
    info.mVisible=false;
    info.mFlags=0;
    blip.CheckForRemoval();
}
} // namespace Moho
