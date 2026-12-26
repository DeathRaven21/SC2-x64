#include "CollisionManipulator.h"
#include "AniActorReflect.h"
#include "AniLuaInternal.h"
#include "BlueprintType.h"
#include "EntityScript.h"
#include "Orientation.h"
#include "RWeakPtrType.h"
#include "STIMap.h"
#include "Sim.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;

LuaMetatableFactory& CollisionMethods() {                                     // 0x1577d44
    static LuaMetatableFactory factory{LuaSaveSlot::Collision};
    return factory;
}

void LoadCollision(ReadArchive* a,void* object,int,RRef*) {                    // 0x710120
    auto& m=*static_cast<CCollisionManipulator*>(object);
    RRef owner{};
    a->Read(RTYPE_Of<IAniManipulator>(),static_cast<IAniManipulator*>(&m),&owner);
    owner={};
    m.mUnit=RWeakPtrType<Unit>::ReadTarget(a,&owner);
    a->ReadBool(&m.mChecking);
    a->ReadBool(&m.mCheckTerrain);
}

void SaveCollision(WriteArchive* a,void* object,int,RRef*) {                   // 0x7101b0
    auto& m=*static_cast<CCollisionManipulator*>(object);
    RRef owner{};
    a->Write(RTYPE_Of<IAniManipulator>(),static_cast<IAniManipulator*>(&m),&owner);
    owner={};
    a->WritePointer(REF_MakeDynamic(m.mUnit),kTrackUnowned,&owner);
    a->WriteBool(m.mChecking);
    a->WriteBool(m.mCheckTerrain);
}
} // namespace

void CCollisionManipulator::RegisterReflection() {
    ANIACTOR_RegisterReflection();
    static BlueprintType<CCollisionManipulator> type("CCollisionManipulator",
        ".?AVCCollisionManipulator@Moho@@",[](auto& t) {
            t.Defaults();
            t.template Base<IAniManipulator>();
        });
    static SerSaveLoadHelper<CCollisionManipulator> fields(LoadCollision,SaveCollision);
}

RType* CCollisionManipulator::GetClass() const { return RTYPE_Of<CCollisionManipulator>(); }
RRef CCollisionManipulator::GetDerivedObjectRef() { return {this,GetClass()}; }

CCollisionManipulator::CCollisionManipulator(Unit& unit,Sim& sim)
    : IAniManipulator(unit.mActor ? *unit.mActor : throw std::logic_error("collision detector needs an actor"),
                      sim,99),mUnit(&unit) {
    if (sim.mLua) Initialize(CollisionMethods().Get(sim.mLua));
}

void CCollisionManipulator::Disable() {
    mChecking=false;
    for (auto& binding:mBones) binding.extra&=~1;
}

void CCollisionManipulator::Update() {
    if (!mChecking || !mUnit || !mController || !mController->mPose) return;
    const auto pose=mController->mPose;
    for (unsigned i=0;i<mBones.size();++i) {
        auto& binding=mBones[i];
        if (!(binding.flags&0x8000)) continue;
        auto* bone=pose->Bone(binding.index);
        if (!bone) continue;
        auto point=bone->World().position;
        const char* method=nullptr;
        if (mCheckTerrain) {
            auto* map=mUnit->mSim ? mUnit->mSim->mMap : nullptr;
            if (!map) continue;
            bool below=map->SurfaceHeight(point.x,point.z)>point.y;
            if (bool(binding.extra&2)==below) continue;
            binding.extra^=2;
            method=below ? "OnAnimTerrainCollision" : "OnNotAnimTerrainCollision";
        } else {
            point=draw::ToLocalPoint(mUnit->GetTransform(),point);
            if (!(point.y<.1f)) {
                binding.extra&=~1;
                continue;
            }
            if (binding.extra&1) continue;
            binding.extra|=1;
            method="OnAnimCollision";
        }
        auto* skeleton=mController->mPose ? mController->mPose->Skeleton() : nullptr;
        if (!skeleton || unsigned(binding.index)>=skeleton->Bones().size()) continue;
        auto* name=skeleton->Bones()[binding.index].name.c_str();
        // A callback can destroy its detector. Do not touch the list again
        // after a Lua Destroy call invalidates this script object.
        ScopedWeakPtr<CScriptObject> alive(this);
        CallEntityMethod(*mUnit,method,name,point);
        if (!alive.Get()) return;
    }
}

namespace {
using namespace ani_lua;
using Detector=CCollisionManipulator;

int CreateDetector(lua_State* L) {                                            // 0x70f140
    auto* unit=Unit::Require(L,1);
    if (!unit->mActor || !unit->mSim) return 0;
    auto m=std::make_unique<Detector>(*unit,*unit->mSim);
    if (!m->Table().PushArgument(L).IsPresent()) lua_pushnil(L);
    m.release();
    return 1;
}
int Terrain(lua_State* L) {                                                   // 0x70f2c0
    Require<Detector>(L)->EnableTerrainCheck(LuaArgument(L,2).ToBoolean());
    return 0;
}
int Enable(lua_State* L) { Require<Detector>(L)->Enable();return 0; }          // 0x70f400
int Disable(lua_State* L) { Require<Detector>(L)->Disable();return 0; }        // 0x70f530
int WatchBone(lua_State* L) {                                                 // 0x70f670
    auto* detector=Require<Detector>(L);
    if (detector->mController) {
        int i=LookupBone(*detector->mController,LuaArgument(L,2));
        if (i!=-1) detector->AddBone(i);
    }
    return 0;
}
} // namespace

const std::array<LuaBinding,5> CollisionLuaBindings::entries{{
    {"CreateCollisionDetector","CreateCollisionDetector(unit) -- create a collision detection manipulator",Invoke<CreateDetector>},
    {"EnableTerrainCheck","Make manipulator check for terrain height intersection",Invoke<Terrain>},
    {"Enable","Fixme: this should just use base manipulator enable/disable",Invoke<Enable>},
    {"Disable","Fixme: this should just use base manipulator enable/disable",Invoke<Disable>},
    {"WatchBone","CollisionDetector:WatchBone(bone) -- add the given bone to those watched by this manipulator",Invoke<WatchBone>}
}};

CollisionLuaBindings::CollisionLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.CollisionManipulator",CollisionMethods(),"CCollisionManipulator"),
      mBase(groups.sim,CollisionMethods(),AniManipulatorMethods(),"CCollisionManipulator",
            "derived from IAniManipulator") {
    CCollisionManipulator::RegisterReflection();
    mMethods[0]=std::make_unique<CScrLuaBinder>(groups.sim,entries[0]);
    for (int i=1;i<=4;++i)
        mMethods[i]=std::make_unique<CScrLuaBinder>(groups.sim,entries[i],"CCollisionManipulator",&CollisionMethods());
}
} // namespace Moho
