#pragma once
#include "damage_area.h"
#include "damageforce_fixture.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"

namespace force {
struct World : damagearea::Native {
    RUnitBlueprint excluded{"outside",&rules};
    Unit units[num];
    std::unique_ptr<CUnitMotion> motions[num];
    CRandomStream random;
    World() {
        sim.mRandom=&random;
        excluded.mBlueprintOrdinal=9;
        Check(!vm.Run(script,"@motion"));
        for (U j=0;j<num;++j) {
            auto& u=units[j];
            u.mSim=&sim;u.mConstant.mEntity.value=n+j+1;
            u.mConstant.mBlueprint=j==5 ? &excluded:&bp;
            u.mArmy=armies+(j&1);
            u.mSpatial=std::make_unique<EntitySpatialState>();
            u.mSpatial->entry=std::make_unique<SpatialEntry>(db,j==6 ? 0x200:0x100,&u);
            lua_getglobal(L,("u"+std::to_string(j)).c_str());
            Check(u.CScriptObject::Attach(LuaObject(L,-1)));
            lua_settop(L,0);
        }
    }
    ~World() { for (auto& u:units) u.mUnitMotion=nullptr; }
    void Begin(const Trial& t) {
        Configure(t);
        random.mTwister.Seed(t.mask);
        for (U j=0;j<num;++j) {
            auto& u=units[j];
            motions[j]=std::make_unique<CUnitMotion>(u);
            u.mUnitMotion=t.HasMotion(j)?motions[j].get():nullptr;
            u.mUnitVariable.mMovement=t.Air(j)?RULEUMT_Air:RULEUMT_Land;
            u.mVariable.mLayer=t.Air(j)?LAYER_Air:LAYER_Land;
            u.mVariable.mUnknown114=t.Building(j);u.mVariable.mUnknown115=t.Dead(j);
            PhysBodyParameters params{1+j*.625f,1,1,1,{.15f,.25f,2.f},{}};
            u.mBody=std::make_unique<SPhysBody>(nullptr,params);
            auto& shape=t.shapes[j];
            auto& spatial=*u.mSpatial;
            spatial.collision=std::make_unique<DColPrimSphere>(shape,Vec{});
            spatial.bounds=draw::Enclose(shape);
            u.mVariable.mTransform28={{1,0,0,0},shape.center};
            spatial.entry->Update(spatial.bounds);
        }
    }
    void Trace() {
        lua_getglobal(L,"result");
        std::printf("%u [%s] ",U(random.mTwister.mIndex),lua_tostring(L,-1));
        lua_pop(L,1);
        for (U j=0;j<num;++j) {
            auto& u=units[j];auto& m=*motions[j];
            std::printf("%u/%u ",U(u.mVariable.mLayer),U(m.mState));
            Print(&u.mBody->mVelocity,3); Print(&m.mVelocity,3); Print(&m.mAngularMomentum,3);
        }
        std::putchar('\n');Check(!lua_gettop(L));
    }
};
} // namespace force