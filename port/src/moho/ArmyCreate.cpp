#include "ArmyImpl.h"
#include "AiReconDB.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "GameColors.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "LaunchInfo.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "ResearchQueue.h"
#include "ResearchTask.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimEconomy.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string Text(const LuaObject& value) {
    if (!value.State()) return {};
    const char* p=value.PushArgument().ToString();
    std::string result=p ? p:"";
    lua_pop(value.State(),1);
    return result;
}
float Number(const LuaObject& value) {
    float v=value.PushArgument().ToNumber();
    lua_pop(value.State(),1);
    return v;
}
int Integer(const LuaObject& value) {
    int v=value.PushArgument().ToInteger();
    lua_pop(value.State(),1);
    return v;
}
bool Boolean(const LuaObject& value) {
    bool v=value.PushArgument().ToBoolean();
    lua_pop(value.State(),1);
    return v;
}

// 0x8108c0. The file is indexed by the scenario army name rather than
// player name. Slot names and modifier values remain in the simulation VM.
void LoadGlobalAbilities(CArmyImpl& army) {
    lua_State* L=army.GetSim()->mLua;
    auto module=LuaImport(L,"/abilities/global_abilities.bp");
    if (!module.Push()) return;
    auto global=LuaRawField(LuaObject(L,-1),"GlobalAbilities");
    lua_pop(L,1);
    if (!LuaIsTable(global)) return;
    auto entries=LuaRawField(global,army.mConstant.mArmyName.c_str());
    if (!LuaIsTable(entries)) return;
    for (LuaTableIterator it(entries);it;++it)
        army.AddAbility(Text(it.Key()),it.Value());
}

void ConfigureLimits(CArmyImpl& army,const LuaObject& options,int extent) {
    auto cap=LuaRawField(options,"UnitCap");
    int count=500;
    if (cap.Type()==LUA_TSTRING) {
        int parsed=std::atoi(Text(cap).c_str());
        if (parsed) count=parsed;
    } else if (cap.Type()==LUA_TNUMBER) count=Integer(cap);
    army.SetUnitCap(float(count));

    auto* L=army.GetSim()->mLua;
    lua_getglobal(L,"ScenarioInfo");
    LuaObject scenario(L,-1);
    lua_pop(L,1);
    auto field=[&](const std::string& key) {
        return LuaIsTable(scenario) ? LuaRawField(scenario,key.c_str()) : LuaNil(L);
    };
    auto option=LuaRawField(options,"NoRushOption");
    if (!LuaIsNil(option)) {
        auto s=Text(option);
        if (s=="5") army.SetNoRushMinutes(5);
        if (s=="10") army.SetNoRushMinutes(10);
        if (s=="20") army.SetNoRushMinutes(20);
        auto radius=field("norushradius");
        army.SetNoRushRadius(LuaIsNil(radius) ? 100.f:Number(radius));
        auto x=field("norushoffsetX_"+army.mConstant.mArmyName);
        auto y=field("norushoffsetY_"+army.mConstant.mArmyName);
        if (LuaIsNil(x) || LuaIsNil(y)) army.SetNoRushOffset(0,0);
        else army.SetNoRushOffset(Number(x),Number(y));
    }

    int limit=extent>=4096 ? 20000 : extent>=2048 ? 10000 : extent>=1024 ? 2000 :
              extent>=512 ? 1000 : 500;
    auto path=[&](const char* name) {
        auto value=field(name);
        if (LuaIsNil(value)) return limit;
        float f=Number(value);
        // __ftol2 gives the low word of a signed 64-bit conversion. For
        // invalid conversions the x87 integer indefinite has low word zero.
        return f>=-0x1p63f && f<0x1p63f ? int(std::int64_t(f)) : 0;
    };
    army.mPathLand=path("pathcap_land");
    army.mPathSea=path("pathcap_sea");
    army.mPathBoth=path("pathcap_both");
    army.mVariable.mValues17C[2]=army.UnitCap();
}
} // namespace

std::unique_ptr<CArmyImpl> CArmyImpl::Create(Sim& sim,unsigned index,
        const ArmyLaunchInfo& launch,const LuaObject& setup,const LuaObject& options,bool focus) {
    if (!sim.mRules || !sim.mMap || !sim.mLua || !sim.mRandom || !sim.mEntities)
        throw std::logic_error("incomplete simulation for army creation");
    if (!LuaIsTable(setup) || !LuaIsTable(options))
        throw std::invalid_argument("army setup and options must be tables");
    auto out=std::make_unique<CArmyImpl>();                                     // 0x80be40
    auto& army=*out;
    army.mSim=&sim;                                                           // 0x80c040
    SEconValue stored;
    stored.mResearch=Number(LuaRawField(options,"InitialResearch"));
    stored.mMass=Number(LuaRawField(options,"InitialMass"));
    stored.mEnergy=Number(LuaRawField(options,"InitialEnergy"));
    army.mEconomy=std::make_unique<CEconomy>(&sim,index,stored);
    army.mFirstUnitOrdinal=~0u;
    army.mLastUnitOrdinal=0;
    army.SetUnitCap(1);
    army.SetIgnoreUnitCap(false);
    army.mPathLand=army.mPathSea=army.mPathBoth=2000;
    army.PickStartPosition();

    auto& c=army.mConstant;
    auto& v=army.mVariable;
    c.mIndex=index;
    c.mArmyName=Text(LuaRawField(setup,"ArmyName"));
    c.mPlayerName=Text(LuaRawField(setup,"PlayerName"));
    c.mCivilian=Boolean(LuaRawField(setup,"Civilian"));
    v.mPersonality=Boolean(LuaRawField(setup,"Human")) ? "Human":Text(LuaRawField(setup,"AIPersonality"));
    v.mFaction=Integer(LuaRawField(setup,"Faction"))-1;
    auto& colors=GetGameColors();
    if (c.mCivilian) {
        v.mArmyColor=colors.Civilian();
        v.mPlayerColor=colors.Civilian();
        v.mPlayerColor2=colors.Civilian();
    } else {
        v.mArmyColor=colors.Icon(Integer(LuaRawField(setup,"ArmyColor")),v.mFaction);
        v.mPlayerColor=colors.Primary(Integer(LuaRawField(setup,"PlayerColor")),v.mFaction);
        v.mPlayerColor2=colors.Secondary(Integer(LuaRawField(setup,"PlayerColor")),v.mFaction);
    }
    v.mEconomy=army.mEconomy->mTotals;
    v.mUnknown54=army.mEconomy->mSharing;
    v.mUnknownB8=focus;
    v.mSets[ALLIANCE_Ally].Add(index);
    v.mCategories[0]=sim.mRules->LookupCategory("ALLUNITS");
    v.mCategories[1]=sim.mRules->LookupCategory("ALLUNITS");
    v.mSetC0=launch.mCommandSources;

    int extent=std::max(sim.mMap->Width(),sim.mMap->Height());
    army.mInfluenceOwner=std::make_unique<CInfluenceMap>(sim,army);
    army.mInfluenceMap=army.mInfluenceOwner.get();
    army.mBrain=std::make_unique<CAiBrain>(army);
    bool fog=Text(LuaRawField(options,"FogOfWar"))!="none";
    army.mReconOwner=std::make_unique<CAiReconDBImpl>(army,fog);               // 0x6808e0
    army.mRecon=army.mReconOwner.get();
    for (int i:{2,3,0,1,4,5,6,7}) c.mGrids[i]=army.mRecon->Grid(EIntel(i+1));
    auto* pool=army.MakePlatoon("Pool","");
    pool->AddSquad(ESquadClass(0),nullptr);
    pool->mUniqueName="ArmyPool";
    army.mStats=std::make_unique<CArmyStats>(army.mBrain.get());
    army.mQueueOwner=std::make_unique<CResearchQueue>(&army);
    army.mResearchQueue=army.mQueueOwner.get();
    army.mDispatchOwner=MakeResearchDispatch(army);
    army.mResearchDispatch=army.mDispatchOwner.get();
    army.LoadResearchDefinitions();

    if (const auto* units=sim.mRules->Units()) {
        for (const auto& entry:*units) {
            if (!entry.second) continue;
            unsigned ordinal=unsigned(entry.second->mBlueprintOrdinal);
            army.mFirstUnitOrdinal=std::min(army.mFirstUnitOrdinal,ordinal);
            army.mLastUnitOrdinal=std::max(army.mLastUnitOrdinal,ordinal);
        }
    }
    // In the empty catalog the original subtraction wraps and allocates two.
    army.mUnitSets.resize(army.mLastUnitOrdinal-army.mFirstUnitOrdinal+1);
    ConfigureLimits(army,options,extent);
    army.mStats->GetFloatItem("Units_Active");                                // 0x8196f0
    LoadGlobalAbilities(army);
    return out;
}
} // namespace Moho
