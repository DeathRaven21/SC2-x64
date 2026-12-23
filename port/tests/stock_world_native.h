#pragma once
#include "../src/moho/StockGameData.h"
#include "stock_army_native.h"
#include "../src/moho/SimArchive.h"
#include "../src/moho/SimResume.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/LuaUtility.h"
#include "../src/moho/DecalBuffer.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/ScrDiskWatcher.h"
#include "../src/moho/LuaTask.h"
#include "../src/moho/PropCreate.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/SimulationMap.h"
#include "../src/moho/UnitCreate.h"
#include <cstdint>
#include <cstring>
#include <map>

namespace stockworld {
using namespace Moho;
using namespace gpg;
using stockskirmish::Require;
using stockarmy::CheckStage;

// The script state, effects and map have their own owners. In particular,
// teardown of a running factory job can dispatch OnFailedToBuild and
// create a light. That callback must run in the restored world's VM.
// Release the task stacks before the spawn service, then the deferred
// entities before their armies, commands and spatial index.
struct World {
    SimBoot boot;
    Sim& sim=boot.State();
    ScopedWeakPtr<CTaskThread> ping,groups;
    void CheckPostLoad() {
        // The supplied OnPostLoad starts exactly two UI synchronization
        // coroutines. Validate their entry points before their first tick.
        auto check=[&](DListNode* node,const char* path,int line) {
            Require(node!=&sim.mStage96C.mRunning,"missing post-load thread");
            auto* thread=static_cast<CTaskThread*>(node);
            auto* task=dynamic_cast<CLuaTask*>(thread->mTaskTop);
            Require(task && task->mThread==thread && !task->mNext,"post-load Lua task");
            auto* L=task->State();
            Require(lua_isfunction(L,1),"post-load entry point");
            lua_pushvalue(L,1);
            lua_Debug info{};
            Require(lua_getinfo(L,">S",&info) && std::strstr(info.source,path) &&
                    info.linedefined==line,"unexpected post-load callback");
            return thread;
        };
        auto* last=sim.mStage96C.mRunning.mPrev;
        groups.Set(check(last,"SimPingGroup.lua",80));
        ping.Set(check(last->mPrev,"SimPing.lua",96));
        auto* L=sim.mLua;
        // The script creates a Sync table in this module's environment.
        auto module=LuaImport(L,"/lua/SimSync.lua");
        Require(module.Push() && lua_istable(L,-1),"missing SimSync module");
        lua_getfield(L,-1,"Sync");
        Require(lua_istable(L,-1),"missing post-load Sync table");
        lua_getfield(L,-1,"IsSavedGame");
        Require(lua_toboolean(L,-1),"missing post-load sync flag");
        lua_pop(L,3);
    }
    void CheckIntel() {
        // Sensor counts are reconstructed after reading the army graph.
        // Compare against a fresh projection of all active handles, ignoring
        // the original grids' transient delayed removals.
        std::map<CIntelGrid*,std::unique_ptr<CIntelGrid>> expected;
        for (const auto& item:sim.mEntities->Entries()) {
            auto& space=item.second->mSpatial;
            if (!space || !space->intel) continue;
            for (const auto& owned:space->intel->mSensors) {
                if (!owned || !owned->mActive || !owned->mRadius) continue;
                auto add=[&](const std::shared_ptr<CIntelGrid>& grid) {
                    if (!grid) return;
                    auto& projection=expected[grid.get()];
                    if (!projection) projection=std::make_unique<CIntelGrid>(grid->Map(),grid->Step());
                    projection->Add(owned->mCenter,owned->mRadius);
                };
                if (auto* counter=dynamic_cast<CIntelCounterHandle*>(owned.get())) {
                    auto* owner=counter->Owner();
                    Require(counter->Simulation()==&sim && owner,"missing counter owner");
                    for (unsigned i=0;i<sim.mArmies.size();++i) {
                        auto* db=sim.mArmies[i]->GetRecon();
                        if (db && db!=owner && (!owner->Owner() || !owner->Owner()->IsAlly(i)))
                            add(db->Grid(counter->Type()));
                    }
                } else add(owned->mGrid);
            }
        }
        Require(!expected.empty(),"missing intel sensors");
        for (const auto& [grid,projection]:expected)
            Require(grid->Cells()==projection->Cells(),"restored sensor projection");
    }
    std::vector<std::pair<ScopedWeakPtr<IEffect>,LuaObject>> effectSlots;
    void CheckEffectSlots() {
        for (auto& [weak,holder]:effectSlots) {
            auto* L=holder.State();
            Require(holder.Push(),"restored effect holder");
            bool valid=false;
            auto* object=CScriptObject::Find(L,-1,&valid);
            lua_pop(L,1);
            Require(valid && object==weak.Get(),"stale restored effect");
        }
    }
    explicit World(Sim& host) {
        LaunchInfoNew launch;
        SimInit options;
        options.mapName="/maps/sc2_mp_001/sc2_mp_001.scmap";
        launch.mMap=STIMap::LoadTerrain(options.mapName);
        launch.mUnknown6c=Moho::StockGameData::Language();
        launch.mRandomSeed=73531;
        launch.mUnknown68=0;
        launch.mCommandSources.push_back({0,"Player 1",0});
        boot.InitializeMap(launch,dynamic_cast<RRuleGameRulesImpl&>(*host.mRules),options);
        // The army list, scenario tables and AI setup are supplied by the
        // stream. The loader starts with just the map and runtime bindings.
        boot.PrepareRestore(launch);
        sim.mBeat=host.mBeat;
        sim.mFocusArmy=host.mFocusArmy;
        sim.mPreviousFocusArmy=host.mPreviousFocusArmy;
        Require(sim.mArmies.empty() && !sim.mSkirmish && !sim.mConstruction && !sim.mGraphs,
                "restore unexpectedly created armies or AI utilities");
    }
    ~World() {
        boot.DestroySession();
        sim.mStage96C.DestroyThreads();
        sim.mStage958.DestroyThreads();
        sim.mTaskStage.DestroyThreads();
        sim.mStage994.DestroyThreads();
    }
};

// Inspect aliases before Reset releases the archive's temporary owners.
struct Writer final : BinaryWriteArchive {
    using BinaryWriteArchive::BinaryWriteArchive;
    size_t count=0;
    void Reset(bool error) override {
        Require(!error && !mResets,"unexpected world write reset");
        count=mPointers.size();
        for (auto& it:mPointers) Require((it.second>>30)!=kTrackUnowned,"unowned saved world reference");
        BinaryWriteArchive::Reset(error);
    }
};

struct Reader final : BinaryReadArchive {
    Sim &before,&after;
    Reader(const std::shared_ptr<FILE>& file,Sim& x,Sim& y)
        : BinaryReadArchive(file),before(x),after(y) {}
    size_t count=0;
    void Reset(bool error) override {
        Require(!error && !count,"unexpected world read reset");
        count=mPointers.size();
        for (auto& entry:mPointers) Require(entry.mState!=kTrackUnowned,"unowned loaded world reference");
        CheckStage(&before.mStage96C,&after.mStage96C);
        BinaryReadArchive::Reset(error);
    }
};

inline void CheckAdoption(Reader& a,World& copy) {
    auto duplicate=[&](auto read) {
        bool rejected=false;
        try { (copy.boot.*read)(a); }
        catch (const std::logic_error&) { rejected=true; }
        Require(rejected,"duplicate session ownership");
    };
    duplicate(&SimBoot::ReadDecals);
    duplicate(&SimBoot::ReadEffects);
    duplicate(&SimBoot::ReadUtilities);
    auto& effects=dynamic_cast<CEffectManagerImpl&>(*copy.sim.mEffects);
    Require(&effects.GetSim()==&copy.sim,"restored effect manager");
    effects.ForEachEffect([&](auto& value){
        auto& effect=dynamic_cast<CEffectImpl&>(value);
        Require(effect.mOwner==copy.sim.mEffects,"effect owner");
        if (effect.Holder().State()) copy.effectSlots.emplace_back(&effect,effect.Holder());
    });
}

inline void CheckArmies(Sim& src,Sim& dst) {
    Require(src.mArmies.size()==2 && dst.mArmies.size()==2,"world army count");
    for (size_t i=0;i<2;++i) {
        auto* old=src.mArmies[i];
        auto* army=dst.mArmies[i];
        Require(army && old!=army && army->GetSim()==&dst &&
                old->mConstant.mIndex==army->mConstant.mIndex,"world army owner");
        auto* brain=army->GetBrain();
        auto* prior=old->GetBrain();
        Require(brain && prior && prior!=brain && brain->mArmy==army && brain->mSim==&dst,
                "world brain owner");
        for (int j=0;j<6;++j) {
            auto* stage=prior->mTaskStages[j];
            if (stage) CheckStage(stage,brain->mTaskStages[j]);
            else Require(!brain->mTaskStages[j],"unexpected army task stage");
        }
        Require(army->mPlatoons.size()==old->mPlatoons.size(),"world platoon count");
        for (size_t j=0;j<army->mPlatoons.size();++j) {
            auto* p=army->mPlatoons[j];
            auto* q=old->mPlatoons[j];
            Require(p && p!=q && p->mArmy==army && p->mSim==&dst &&
                    p->mUniqueName==q->mUniqueName,"world platoon links");
        }
        auto* dispatch=dynamic_cast<IResearchDispatchImpl*>(army->mResearchDispatch);
        Require(dispatch && dispatch->mArmy==army && dispatch->mThread &&
                dispatch->mThread->mStage==&dst.mStage994 && dispatch->mQueue==army->mResearchQueue,
                "world research dispatch");
    }
}

inline void CheckEntities(Sim& src,Sim& dst) {
    auto& from=*src.mEntities;
    auto& to=*dst.mEntities;
    Require(src.mSpawn->ActiveCount()==dst.mSpawn->ActiveCount() &&
            from.mDeferred.size()==to.mDeferred.size() && from.mHeap.size()==to.mHeap.size(),
            "world entity owners");
    auto copy=to.Entries().begin();
    for (auto& [id,old]:from.Entries()) {
        Require(copy!=to.Entries().end() && copy->first==id,"world entity index");
        auto* e=(copy++)->second;
        if (!old) { Require(!e,"world reserved ID"); continue; }
        Require(e && e!=old && typeid(*e)==typeid(*old) && e->mSim==&dst &&
                e->mConstant.mEntity.value==id && e->mConstant.mBlueprint==old->mConstant.mBlueprint,
                "world entity identity");
        Require(e->mArmy==(old->mArmy ? dst.mArmies.at(old->mArmy->mConstant.mIndex):nullptr),
                "world entity army");
        Require(stockarmy::SamePoint(e->mVariable.mTransform28.position,old->mVariable.mTransform28.position) &&
                e->mVariable.mUnknown64==old->mVariable.mUnknown64,"world entity state");
        if (auto* u=e->AsUnit()) {
            auto* prior=old->AsUnit();
            Require(u->WeaponCount()==prior->WeaponCount() &&
                    (!u->mAttacker || u->mAttacker!=prior->mAttacker),"world unit weapons");
        }
    }
    Require(copy==to.Entries().end(),"unexpected restored entity");
    auto& commands=dst.mCommandManager->mCommands;
    for (auto& [id,old]:src.mCommandManager->mCommands) {
        auto* c=commands.at(id);
        Require(c && c!=old && c->mSim==&dst && c->mVariable.mType==old->mVariable.mType &&
                c->mSequence==old->mSequence && c->mUnits.mMembers.size()==old->mUnits.mMembers.size(),
                "world command owner");
    }
}

inline void CheckClock(Sim& src,Sim& dst) {
    Require(dst.mFocusArmy==src.mFocusArmy && dst.mPreviousFocusArmy==src.mPreviousFocusArmy,
            "host army selection");
    Require(dst.mTick==src.mTick && dst.mBeat==src.mBeat && dst.mCommandSequence==src.mCommandSequence,
            "world clock and command sequence");
    Require(dst.mLua!=src.mLua && !lua_gettop(dst.mLua) && SIM_FromLua(dst.mLua)==&dst &&
            dst.mMap!=src.mMap && dst.mResources!=src.mResources &&
            dst.mResources->Deposits().size()==src.mResources->Deposits().size(),"world host bindings");
    const auto& b=src.mMap->PlayableArea();
    const auto& d=dst.mMap->PlayableArea();
    Require(b.x0==d.x0 && b.y0==d.y0 && b.x1==d.x1 && b.y1==d.y1,"world playable bounds");
    auto& r=*dst.mRandom;
    auto& before=*src.mRandom;
    Require(&r!=&before && r.mTwister.mIndex==before.mTwister.mIndex &&
            std::equal(std::begin(r.mTwister.mState),std::end(r.mTwister.mState),before.mTwister.mState) &&
            r.mHasSpare==before.mHasSpare && r.mSpare==before.mSpare,"world random state");
    Require(src.mCommandManager->mCommands.size()==dst.mCommandManager->mCommands.size(),
            "world active command count");
}

inline void CheckDecals(Sim& src,Sim& dst) {
    auto* old=SIM_Control(src).decals;
    auto* buffer=SIM_Control(dst).decals;
    Require(old && buffer && old!=buffer && buffer->mSim==&dst &&
            buffer->mAdded.empty() && buffer->mRemoved.empty(),"world decal buffer");
    std::map<unsigned,std::set<CDecalHandle*>> expires;
    auto* link=buffer->mHandles.mNext;
    stockarmy::Each(old->mHandles,[&](auto* n) {
        Require(link!=&buffer->mHandles,"missing restored decal");
        auto* from=static_cast<CDecalHandle*>(n);
        auto* item=static_cast<CDecalHandle*>(link);
        auto& a=from->mInfo;
        auto& b=item->mInfo;
        Require(item!=from && item->mVisible==from->mVisible && item->mCreatedAt==from->mCreatedAt &&
                !item->mPublished && a.mId==b.mId && a.mArmy==b.mArmy && a.mExpires==b.mExpires &&
                a.mType==b.mType && a.mTextures==b.mTextures && a.mLimitedVisibility==b.mLimitedVisibility &&
                a.mLodParam==b.mLodParam && stockarmy::SamePoint(a.mPosition,b.mPosition) &&
                stockarmy::SamePoint(a.mSize,b.mSize) && stockarmy::SamePoint(a.mRotation,b.mRotation),
                "world decal fields");
        if (b.mExpires) expires[b.mExpires].insert(item);
        if (from->Table().State()) {
            Require(item->Table().State()==dst.mLua && item->Table().Push() &&
                    CScriptObject::Find(dst.mLua,-1)==item,"world decal script binding");
            lua_pop(dst.mLua,1);
        }
        link=link->mNext;
    });
    Require(link==&buffer->mHandles && buffer->mExpires==expires,"world decal expiry index");
}

inline void CheckUtilities(const Sim& src,const Sim& dst,bool fresh=false) {
    auto* c=dst.mConstruction;
    auto* before=src.mConstruction;
    Require(c && before && c!=before && c->mSim==&dst && c->mInitialized==before->mInitialized &&
            c->mBuildingIdToType==before->mBuildingIdToType &&
            c->mBuildingTypeToId==before->mBuildingTypeToId &&
            c->mTemplates==before->mTemplates,"world construction tables");

    auto same=[](const auto& a,const auto& b) {
        return a.mName==b.mName && a.mPosition.x==b.mPosition.x &&
               a.mPosition.y==b.mPosition.y && a.mPosition.z==b.mPosition.z;
    };
    auto* g=dst.mGraphs;
    auto* old=src.mGraphs;
    Require(g && old && g!=old && g->mSim==&dst && g->mGraphDistance==old->mGraphDistance &&
            g->mMarkers.size()==old->mMarkers.size() && g->mTrees.size()==old->mTrees.size(),
            "world marker utility");
    for (auto& [category,list]:old->mMarkers) {
        auto& values=g->mMarkers.at(category);
        Require(values.size()==list.size(),"world marker count");
        for (size_t i=0;i<list.size();++i) Require(same(values[i],list[i]),"world marker record");
    }
    for (auto& [key,tree]:old->mTrees) {
        auto& loaded=g->mTrees.at(key);
        Require(tree.mName==loaded.mName && tree.mNodes.size()==loaded.mNodes.size(),"world marker tree");
        for (auto& [name,node]:tree.mNodes) {
            auto& point=loaded.mNodes.at(name);
            Require(same(node,point) && node.mAdjacent==point.mAdjacent && node.mValue3C==point.mValue3C,
                    "world marker node");
            // Once a beat runs, pathfinding can populate the traversal state.
            if (fresh) Require(!point.mPrevious && !point.mFlag4C,"world graph scratch state");
        }
    }
}

inline void CheckWorld(Sim& src,World& copy) {
    auto& dst=copy.sim;
    CheckClock(src,dst);
    CheckStage(&src.mTaskStage,&dst.mTaskStage);
    CheckStage(&src.mStage958,&dst.mStage958);
    CheckStage(&src.mStage994,&dst.mStage994);
    CheckStage(&src.mStage96C,&dst.mStage96C,copy.ping.Get(),copy.groups.Get());
    CheckArmies(src,dst);
    CheckEntities(src,dst);
    CheckUtilities(src,dst);
    Require(bool(src.mSkirmish)==bool(dst.mSkirmish),"world AI utility presence");
    if (!src.mSkirmish) { Require(src.mTick==1,"missing AI utility"); return; }
    auto& old=*src.mSkirmish;
    auto& ai=*dst.mSkirmish;
    Require(&ai!=&old && ai.mSim==&dst && ai.mLastTick==old.mLastTick &&
            ai.mPlatoonQueue.size()==old.mPlatoonQueue.size() && ai.mPending.size()==old.mPending.size(),
            "world AI queues");
    for (size_t i=0;i<ai.mPending.size();++i) {
        auto* u=old.mPending[i].Get();
        Require(ai.mPending[i].Get()==(u ? dst.mEntities->Find(u->GetId()):nullptr),"world pending unit");
    }
}

inline auto Instances() {
    return std::array<int,15>{ScrDiskWatcherTask::InstanceCount(),CLuaTask::InstanceCount(),
        CDecalHandle::InstanceCount(),CResearchTask::InstanceCount(),CResearchCommand::InstanceCount(),
        TaskInstanceCount(),TaskThreadInstanceCount(),CScriptObject::InstanceCount(),
        CPlatoon::InstanceCount(),PlatoonTask::InstanceCount(),CAiBrain::InstanceCount(),
        CUnitCommand::InstanceCount(),Entity::InstanceCount(),ActiveUnitInstances(),ActivePropInstances()};
}

inline auto Effects(Sim& sim) {
    std::vector<CEffectInstance*> list;
    dynamic_cast<CEffectManagerImpl&>(*sim.mEffects).ForEachEffect([&](auto& e){ list.push_back(&e); });
    return list;
}

// A completed beat has already collected expired effects. Compare the
// manager's active ring in order, including references shared across slots.
inline void CheckEffects(Sim& src,Sim& dst) {
    auto before=Effects(src),after=Effects(dst);
    Require(src.mEffects!=dst.mEffects && before.size()==after.size(),"restored effect count");
    std::map<CParticleTexture*,CParticleTexture*> textures,originals;
    auto checkTexture=[&](const ParticleTexturePtr& a,const ParticleTexturePtr& b) {
        if (!a) { Require(!b,"restored null texture"); return; }
        Require(b && a.get()!=b.get() && a->GetName()==b->GetName() &&
                textures.emplace(a.get(),b.get()).first->second==b.get() &&
                originals.emplace(b.get(),a.get()).first->second==a.get(),"restored effect texture alias");
    };
    auto checkParent=[&](const SEntAttachInfo& a,const SEntAttachInfo& b) {
        auto* p=a.mParent.Get();
        Require(a.mParentBone==b.mParentBone && a.mBone==b.mBone &&
                b.mParent.Get()==(p ? dst.mEntities->Find(p->mConstant.mEntity):nullptr) &&
                !std::memcmp(&a.mOffset,&b.mOffset,sizeof(a.mOffset)),"restored effect attachment");
    };
    size_t emitters=0,beams=0,trails=0;
    for (size_t i=0;i<before.size();++i) {
        auto& a=dynamic_cast<CEffectImpl&>(*before[i]);
        auto& b=dynamic_cast<CEffectImpl&>(*after[i]);
        Require(&a!=&b && typeid(a)==typeid(b) && a.mArmy==b.mArmy && a.mAttached==b.mAttached &&
                b.mOwner==dst.mEffects && a.mTextures.size()==b.mTextures.size() &&
                a.mParameters.size()==b.mParameters.size() &&
                (!a.mParameters.size() || !std::memcmp(a.mParameters.begin(),b.mParameters.begin(),
                                                       a.mParameters.size()*sizeof(float))),
                "restored effect base");
        Require(b.Holder().State()==(a.Holder().State()?dst.mLua:nullptr) &&
                b.Table().State()==(a.Table().State()?dst.mLua:nullptr),"restored effect script state");
        checkParent(a.mSource,b.mSource);
        for (size_t j=0;j<a.mTextures.size();++j) checkTexture(a.mTextures[j],b.mTextures[j]);
        if (auto* e=dynamic_cast<CEfxEmitter*>(&a)) {
            ++emitters;
            auto& loaded=static_cast<CEfxEmitter&>(b);
            Require(e->mBlueprint==loaded.mBlueprint && e->mType==loaded.mType &&
                    e->mPending==loaded.mPending && e->mPrepared==loaded.mPrepared &&
                    e->mCurveMask==loaded.mCurveMask && e->mHistoryLimit==loaded.mHistoryLimit,
                    "restored emitter");
            for (unsigned j=0;j<3;++j) checkTexture(e->mParticle.textures[j],loaded.mParticle.textures[j]);
        } else if (auto* t=dynamic_cast<CEfxTrailEmitter*>(&a)) {
            ++trails;
            auto& loaded=static_cast<CEfxTrailEmitter&>(b);
            Require(t->mBlueprint==loaded.mBlueprint && t->mPending==loaded.mPending &&
                    t->mHasDirection==loaded.mHasDirection,"restored trail emitter");
        } else {
            ++beams;
            auto& beam=dynamic_cast<CEfxBeam&>(a);
            auto& loaded=static_cast<CEfxBeam&>(b);
            checkParent(beam.mTarget,loaded.mTarget);
            Require(beam.mBlend==loaded.mBlend && beam.mRefresh==loaded.mRefresh,"restored beam");
            for (unsigned j=0;j<2;++j) checkTexture(beam.mBeam.textures[j],loaded.mBeam.textures[j]);
        }
    }
    std::printf("world effects %d emitters %zu trails %zu beams %zu textures %zu\n",
                dst.mTick,emitters,trails,beams,textures.size());
}

inline void CheckBindings(Sim& sim) {
    auto* L=sim.mLua;
    lua_getglobal(L,"ArmyBrains");
    Require(lua_istable(L,-1),"world ArmyBrains table");
    for (int i=1;i<=2;++i) {
        lua_rawgeti(L,-1,i);
        Require(CScriptObject::Find(L,-1)==sim.mArmies.at(i-1)->GetBrain(),"world brain script alias");
        lua_pop(L,1);
    }
    lua_pop(L,1);
}

inline void CheckSettings(Sim& sim,Sim& copy) {
    Require(copy.mOccupancy && copy.mOccupancy!=sim.mOccupancy &&
            &copy.mOccupancy->map==copy.mMap && copy.mOccupancy->db!=sim.mOccupancy->db,
            "restored map occupancy owner");
    Require(sim.mConsole.mCheatsEnabled==copy.mConsole.mCheatsEnabled &&
            sim.mStopped==copy.mStopped,"restored simulation flags");
    const auto& original=sim.mConsole.mValues;
    const auto& restored=copy.mConsole.mValues;
    Require(original.size()==restored.size(),"restored console length");
    for (size_t i=0;i<original.size();++i) {
        Require(bool(original[i])==bool(restored[i]),"restored console occupancy");
        if (!original[i]) continue;
        auto a=original[i]->Ref(),b=restored[i]->Ref();
        Require(original[i]->mName==restored[i]->mName && a.mObj!=b.mObj && a.mType==b.mType &&
                a.mType->GetLexical(a)==b.mType->GetLexical(b),"restored console variable");
    }
    Require(sim.mShields.size()==copy.mShields.size(),"restored shield count");
    auto p=copy.mShields.begin();
    for (auto* shield:sim.mShields) {
        auto* expected=shield ? copy.mEntities->Find(shield->mConstant.mEntity) : nullptr;
        Require((!shield || expected) && *p++==expected,"restored shield list");
    }
}

inline void CheckDirty(Sim& sim,Sim& copy) {
    auto* p=copy.mDirty.mNext;
    stockarmy::Each(sim.mDirty,[&](auto* n){
        auto* original=static_cast<Entity::DirtyLink*>(n)->entity;
        Require(p!=&copy.mDirty && static_cast<Entity::DirtyLink*>(p)->entity==
                copy.mEntities->Find(original->mConstant.mEntity),"restored dirty order");
        p=p->mNext;
    });
    Require(p==&copy.mDirty,"extra dirty entry");
}

// A restored path agent starts fresh even when its unit is still moving.
// Compare the exact positions of the restored units across independent
// process runs. The uninterrupted simulation remains a separate reference.
inline void TraceMovement(Sim& sim) {
    auto& commands=sim.mCommandManager->mCommands;
    for (auto& item:commands)
        Require(item.second && item.second->mSim==&sim,"restored command ownership");
    std::printf("world positions %d %zu %u %u",sim.mTick,commands.size(),
                sim.mCommandSequence,unsigned(sim.mRandom->mTwister.mIndex));
    for (auto& [id,entity]:sim.mEntities->Entries()) {
        auto* unit=entity ? entity->AsUnit():nullptr;
        if (!unit || !unit->HasUnitMotion() || unit->IsDestroyed()) continue;
        auto p=unit->GetPosition();
        std::printf(" %x",id);
        for (float value:{p.x,p.y,p.z}) {
            std::uint32_t bits;
            std::memcpy(&bits,&value,sizeof(bits));
            std::printf("/%x",bits);
        }
    }
    std::putchar('\n');
}

inline void Snapshot(Sim& sim,freshproduction::LocalClient& source) {
    const auto tick=sim.mTick;
    const auto active=sim.mSpawn->ActiveCount();
    const auto commands=sim.mCommandManager->mCommands.size();
    auto before=Instances();
    auto effects=Effects(sim);
    auto* raw=std::tmpfile();
    Require(raw!=nullptr,"open world archive");
    auto file=std::shared_ptr<FILE>(raw,&std::fclose);
    size_t refs;
    {
        Writer a(file);
        Require(SIM_SaveGameRecord(a,sim) && a.mResets==1 && a.count,"save game record");
        refs=a.count;
    }
    auto length=std::ftell(file.get());
    Require(length>0,"empty world archive");
    std::rewind(file.get());
    {
        World copy(sim);
        {
            Reader a(file,sim,copy.sim);
            SIM_LoadGameRecord(a,copy.boot);
            Require(a.count==refs && std::ftell(file.get())==length,"world archive length");
            CheckAdoption(a,copy);
            copy.CheckPostLoad();
            copy.CheckIntel();
        }
        CheckWorld(sim,copy);
        CheckBindings(copy.sim);
        CheckEffects(sim,copy.sim);
        copy.CheckEffectSlots();
        CheckSettings(sim,copy.sim);
        CheckDirty(sim,copy.sim);
        CheckUtilities(sim,copy.sim,true);
        CheckDecals(sim,copy.sim);
        bool rejected=false;
        try { copy.boot.FinishRestore(); }
        catch (const std::logic_error&) { rejected=true; }
        Require(rejected,"duplicate simulation restore");

        // 0x7aaaab registers fresh agents for every unit retaining motion,
        // including killed units. 0x665e50 reissues active navigation goals.
        // Later checkpoints can move differently on the first restored beat.
        // Compare RNG and command counts for the first twenty beats. Later
        // decisions can diverge once a unit reaches an objective sooner.
        freshproduction::LocalClient client(copy.sim);
        const int steps=tick<=100 ? 20:100;
        for (int i=1;i<=steps;++i) {
            client.Advance();
            Require(copy.sim.mTick==tick+i && !lua_gettop(copy.sim.mLua),"advance restored world");
            Require(sim.mTick==tick+i-1 && effects==Effects(sim),"copy changed source simulation");

            // The counters are global. Charge this beat's changes in the
            // source alone to the expected total after copy destruction.
            auto both=Instances();
            source.Advance();
            auto after=Instances();
            for (size_t j=0;j<before.size();++j) before[j]+=after[j]-both[j];
            effects=Effects(sim);
            Require(!lua_gettop(sim.mLua),"source Lua stack");
            if (tick<=100) CheckWorld(sim,copy);
            else if (i<=20) CheckClock(sim,copy.sim);
            else Require(sim.mTick==copy.sim.mTick && sim.mBeat==copy.sim.mBeat,"late world clock");
            copy.CheckEffectSlots();
            TraceMovement(copy.sim);
        }
    }
    Require(before==Instances() && !lua_gettop(sim.mLua),"world checkpoint teardown");
    Require(effects==Effects(sim),"effects changed during checkpoint");
    std::printf("world restored tick %d entities %zu commands %zu\n",tick,active,commands);
    std::printf("world resumed ticks %d %d\n",tick,sim.mTick);
}

inline void Archive(Sim& sim,freshproduction::LocalClient& client) {
    SIM_RegisterArchive();
    SER_RunHelpers();
    while (sim.mTick<4001) {
        auto tick=sim.mTick+1;
        client.Advance();
        Require(sim.mTick==tick && !lua_gettop(sim.mLua),"live simulation after world checkpoint");
        if (tick==1 || tick==25 || tick==100 || tick==500 || tick==1000 || tick==1500 ||
            tick==2000 || tick==4000) Snapshot(sim,client);
    }
}
} // namespace stockworld
