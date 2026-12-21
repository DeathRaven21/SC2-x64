#pragma once
#include "projsweep_fixture.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/ProjectileCollision.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
extern "C" {
#include <lua.h>
}

namespace projsweep {
using namespace Moho;
struct NativeWorld {
    ScriptState vm;
    lua_State* L=vm.Get();
    HeightMap heights{32,32};
    STIMap map{heights};
    SpatialDB db{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy space{map,mask,mask,&db};
    Sim sim;
    std::unique_ptr<Entity> objects[n];
    Projectile shot,unshaped;
    Entity* Obj(U i) { return i==n ? &unshaped:i<n ? objects[i].get():nullptr; }
    NativeWorld() {
        Landscape(heights);
        sim.mMap=&map;
        sim.mOccupancy=&space;
        sim.mLua=L;
        CScriptObject::Register(L);
        lua_settop(L,0);
        if (vm.Run(script,"@projsweep")) std::abort();
        lua_getglobal(L,"shot");
        if (!shot.CScriptObject::Attach(LuaObject(L,-1))) std::abort();
        lua_settop(L,0);
        shot.mSim=&sim;
        unshaped.mUnknown1D8=2;
        unshaped.mVariable.mUnknown60=1;
        for (U i=0;i<n;++i) {
            if (i%3==0) objects[i]=std::make_unique<Unit>();
            else if (i%3==1) objects[i]=std::make_unique<Prop>();
            else objects[i]=std::make_unique<Projectile>();
            Entity* e=Obj(i);
            e->mUnknown1D8=2;
            e->mSpatial=std::make_unique<EntitySpatialState>();
            e->mSpatial->entry=std::make_unique<SpatialEntry>(db,i%3==0?0x100:i%3==1?0x800:0x400,e);
        }
    }
    void Configure(const Scene& s) {
        shot.mImpactEntity.Set(nullptr);
        map.SetWater(s.wet,s.water);
        for (U j=0;j<n;++j) {
            gpg::Sphere sphere{s.centers[j],s.radius[j]};
            Vec r{s.radius[j],s.radius[j],s.radius[j]};
            auto& state=*Obj(j)->mSpatial;
            state.collision=std::make_unique<DColPrimSphere>(sphere,Vec{});
            state.bounds={sphere.center-r,sphere.center+r};
            state.entry->Update(state.bounds);
            Obj(j)->mVariable.mTransform28.position=sphere.center;
        }
        unshaped.mVariable.mTransform28.position=s.other;
        unshaped.mVariable.mTransform44.position=s.prior;
        shot.mVariable.mTransform28.position=s.start;
        shot.mPendingCoords.position=s.end;
        shot.mVariable.mLayer=s.underwater?LAYER_Water:LAYER_Air;
        shot.mTarget.mType=STITARGET_Entity;shot.mTarget.mEntity.Set(Obj(s.target));
        shot.mLauncher.Set(s.launcher?Obj(0):nullptr);
        shot.mCollideProjectile=s.projectiles;shot.mDestroyOnWater=s.destroy;
        shot.mCollideSurface=s.surface;shot.mCollideEntity=s.entity;
        shot.mUnderwater=s.underwater;
        shot.mAttributes.mDetonateAboveHeight=s.upper;
        shot.mAttributes.mDetonateBelowHeight=s.lower;
        shot.mImpactTime=-1;shot.mImpactKind=0;shot.mImpactPosition={};
        if (vm.Run("result=''","@reset")) std::abort();
    }
    void Show() {
        Print(shot.mImpactTime);Print(shot.mImpactKind);Print(shot.mVariable.mLayer);
        Print(U(shot.mUnderwater));
        for (U k=0;k<3;++k) Print(shot.mImpactPosition[k]);
        U i=0;
        while (i<=n && shot.mImpactEntity.Get()!=Obj(i)) ++i;
        Print(i);
        lua_getglobal(L,"result");std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
        if (lua_gettop(L)) std::abort();
    }
};
} // namespace projsweep
