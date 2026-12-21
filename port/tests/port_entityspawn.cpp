#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "entityspawn_fixture.h"
extern "C" {
#include <lua.h>
}

namespace spawn {
using namespace Moho;
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Shell : Entity {
    using Entity::Entity;
    using Entity::Activate;
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Army army[2];
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    EntityDB db;
    Spec spec;
    RProjectileBlueprint bp{"test",&spec};
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        sim.mLua=L;
        sim.mOccupancy=&map;
        sim.mArmies={army,army+1};
        sim.mEntities=&db;
    }
    void Run(const Scenario& s,U i) {
        auto id=db.Allocate(s.prefix);
        if (i&1) { auto second=db.Allocate(s.prefix);db.Release(id);id=second; }
        sim.mTick=int(s.tick);
        std::unique_ptr<Entity> created;
        if (!s.kind) created=std::make_unique<Entity>(sim,id,s.mask);
        else if (s.kind==1) {
            Check(!vm.Run("item={}","@new"));
            lua_getglobal(L,"item");
            created=std::make_unique<Entity>(sim,LuaObject(L,-1),id);
            Print(U(lua_gettop(L)));lua_settop(L,0);
            Check(!vm.Run("assert(item._c_object~=nil)","@attached"));
        } else {
            auto shell=std::make_unique<Shell>(sim,s.mask);
            Check(shell->mConstant.mEntity.value==0xf0000000 && !shell->mPendingScale && shell->mUnknown240==2);
            Check(sim.mDirty.mPrev==&shell->mDirty && !shell->mThread && !db.Find(id));
            bp.mBlueprintId=s.id;
            bp.mDescription=s.description;
            bp.mCollisionShape=ECollisionShape(s.shape);
            bp.mCollisionTestType=ECollisionTestType(s.test);
            bp.mSizeX=s.sizes[0];bp.mSizeY=s.sizes[1];bp.mSizeZ=s.sizes[2];
            bp.mCollisionOffsetX=s.offset[0];bp.mCollisionOffsetY=s.offset[1];bp.mCollisionOffsetZ=s.offset[2];
            shell->mConstant.mBlueprint=&bp;
            shell->Activate(id);
            created=std::move(shell);
        }
        auto& e=*created;
        Check(e.mSim==&sim && db.Find(id)==&e && sim.mDirty.mPrev==&e.mDirty);
        auto& entry=*e.mSpatial->entry;
        Check(entry.Owner()==&e);
        Check(e.mThread && e.mThread->mStage==&sim.mStage958 && e.mThread->mTaskTop==&e && !e.mOwned);
        Print(U(Entity::InstanceCount()));
        Print(e.mArmy==army?1u:e.mArmy==army+1?2u:e.mArmy?3u:0u);
        Print(e.mConstant.mEntity.value);Print(e.mConstant.mUnknown08);
        Print(U(e.mUnknown1A0)|(U(e.mUnknown1A1)<<8)|(U(e.mUnknown1A2)<<16)|(U(e.mUnknown1A3)<<24));
        Print(entry.Flags());Print(e.mPendingScale);Print(e.mLastTick);Print(e.mUnknown1D8);
        Print(e.mUnknown238);Print(e.mUnknown23C);Print(e.mUnknown240);Print(e.mUnknown244);
        Print(U(e.mUnknown2B4)|(U(e.mTrackWeaponStats)<<8));Print(e.mVariable.mLayer);
        std::printf("[%s]",e.mStatsName.c_str());
        Print(U(e.Table().Type()==LUA_TTABLE));
        auto area=entry.Area();
        Print(U(area.x)|(U(area.y)<<16));Print(U(area.width)|(U(area.height)<<16));
        auto* col=e.mSpatial->collision.get();
        Print(U(col!=nullptr));
        if (col) {
            auto words=[](const auto& value) {
                U raw[sizeof(value)/4];
                std::memcpy(raw,&value,sizeof value);
                for (U word:raw) Print(word);
            };
            words(e.mSpatial->bounds);
            if (auto* box=col->GetBox()) words(*box);
            else words(*col->GetSphere());
            words(col->GetOffset());
            if (i&1) {
                e.mSpatial->entry=std::make_unique<SpatialEntry>(grid,s.mask,&e);
                Check(e.mSpatial->entry->Area()==SpatialArea{});
            }
            bp.mCollisionShape=COLSHAPE_None;
            e.ResetCollision();
            Check(!e.mSpatial->collision && e.mSpatial->entry->Area()==SpatialArea{});
        }
        if ((i&3)==3) {
            // A task holder sees the secondary base and owns the complete Entity.
            std::unique_ptr<CTask> task(created.release());
        } else created.reset();
        Check(!db.Find(id) && sim.mDirty.Empty() && !Entity::InstanceCount());
        sim.mStage958.Tick();
        if (i%5==0) db.Update();
        Check(!lua_gettop(L));
    }
};
} // namespace spawn
int main(int argc,char** argv) { return spawn::Cases<spawn::Native>(argc,argv); }
