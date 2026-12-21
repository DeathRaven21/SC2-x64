#include "shieldlife_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityMesh.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Shield.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
extern "C" {
#include "lua.h"
}

namespace shieldlife {
using namespace Moho;
struct Native {
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army[2];
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RMeshBlueprint mesh{"owner",&spec};
    ScriptState vm;
    lua_State* L=vm.Get();
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    EntityDB db;
    Unit unit{&sim};
    Entity other{&sim};
    Native() {
        CScriptObject::Register(L);lua_settop(L,0);
        sim.mLua=L;sim.mOccupancy=&map;sim.mArmies={army,army+1};sim.mEntities=&db;
        army[0].mConstant.mIndex=0;army[1].mConstant.mIndex=1;
        mesh.mLODs.resize(1);auto& sets=mesh.mLODs[0].mMaterialSets;
        sets.resize(3);sets[0].mName="Base";sets[1].mName="Field";sets[2].mName="Long Owner Texture";
    }
    void Trace(Shield& s,Entity& owner) {
        auto& v=s.mVariable;
        for (float x:v.mUnknown1C) Show(Bits(x));
        Show(v.mVisibility);Show(s.mUnknown1D8);Show(s.mUnknown240);Show(s.mUnknown244);
        Show(Bits(s.mReflectChance));Show(Bits(s.mDamageAbsorb));Show(s.mReactivateTick);Show(s.mShape);
        Show(Bits(s.mSize.x));Show(Bits(s.mSize.y));Show(Bits(s.mSize.z));
        Show(U(v.mUnknown118)|(U(v.mUnknown119)<<8));
        Show(U(s.mActive)|(U(s.mHasPanels)<<8)|(U(s.mRestoreOldHealth)<<16));
        Show(owner.mVariable.mUnknown110);Show(Bits(unit.mUnitVariable.mUnknown2C[1]));
        auto a=s.mSpatial->entry->Area();
        Show(U(a.x)|(U(a.y)<<16));Show(U(a.width)|(U(a.height)<<16));
        Show(bool(s.mSpatial->collision));
        if (s.mSpatial->collision) {
            U raw[6];std::memcpy(raw,&s.mSpatial->bounds,sizeof raw);for (U n:raw) Show(n);
        }
        Show(U(s.mPanels.size())*32);
        if (!s.mPanels.empty()) {
            auto& p=s.mPanels[0];Show(p.mOrnament);Show(p.mTick);Show(p.mActive);
        }
    }
    void Run(const Sample& q,U i) {
        if (!(i%5)) {
            struct Shell : Shield { using Shield::Shield;using Entity::Activate; };
            Shell shell(sim,Shield::ArchiveTag{});
            Check(shell.mSeen.Empty() && !shell.mActive && !shell.mReactivateTick);
            Check(shell.mPanels.capacity()==1 && sim.mShields.empty());
            shell.Activate(db.Allocate(0x40000000));
        }
        if (!(i%5)) sim.mStage958.Tick();
        auto* owner=q.owner?static_cast<Entity*>(&unit):&other;
        owner->mVariable.mMesh=&mesh;owner->mVariable.mUnknown110=99;
        unit.mUnitVariable.mUnknown2C[1]=-1;
        sim.mTick=int(q.tick);
        Check(!vm.Run(setup,"@setup"));lua_getglobal(L,"item");
        ShieldCreationData data{owner,LuaObject(L,-1),q.team,ECollisionShape(q.shape),
                                {q.x,q.y,q.z},{},q.hp,q.regen,q.absorb,q.reflect,q.material};
        auto object=std::make_unique<Shield>(sim,data);
        auto& s=*object;
        lua_settop(L,0);
        auto id=s.mConstant.mEntity;Show(id.value);
        Check(s.mOwner.Get()==owner && db.Find(id)==&s && sim.mShields.size()==1);
        Check(db.mEntitySets.mNext==&s.mSeen && Shield::InstanceCount()==1);
        Trace(s,*owner);
        s.mReflectChance=q.reflect+.5f;s.mDamageAbsorb=q.absorb-.5f;
        s.mVariable.mUnknown1C[0]=q.hp*.25f;
        PanelDef panel{{},nullptr,76,q.tick-(q.expire?41u:40u),true};
        s.mPanels.InsertRange(s.mPanels.end(),&panel,&panel+1);
        s.mHasPanels=true;
        Check(s.Update()==1);
        Trace(s,*owner);
        s.DeactivatePanels();
        s.mActive=false;s.SetCollision(false);SetEntityDisplayFlag(s,false);s.SetOwnerTexture(false);
        s.mReactivateTick=q.tick+1;s.mRestoreOldHealth=q.restore;
        for (U t=0;t<3;++t) {
            sim.mTick=int(q.tick+t);
            Check(s.Update()==1);
            Trace(s,*owner);
        }
        object.reset();
        Check(!db.Find(id) && sim.mShields.empty() && !Shield::InstanceCount());
        Check(sim.mDirty.Empty() && db.mEntitySets.Empty());
        Show(owner->mVariable.mUnknown110);
        sim.mStage958.Tick();db.Update();
        Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace shieldlife
int main(int argc,char** argv) { return shieldlife::Cases<shieldlife::Native>(argc,argv); }
