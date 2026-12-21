#include "weapon_world.h"

namespace projlaunch {
struct Native : WeaponWorld {
    Native() { Bind(); }
    void Step(const Sample& v) {
        auto i=v.index;
        Check(!vm.Run(PrepareShot(i).c_str(),"@prepare"));
        Configure(ConfigureShot(v));
        owner.mConstant.mEntity={0x1522+i};
        owner.mArmy=v.army<2?teams+v.army:nullptr;
        owner.mUnitVariable.mUnknown04[2]=Blocked(i);
        owner.mVariable.mTransform28.position={v.origin[0],v.origin[1],v.origin[2]};
        owner.mVariable.mTransform44.position={v.prev[0],v.prev[1],v.prev[2]};
        owner.mPendingCoords={{v.pose[0],v.pose[1],v.pose[2],v.pose[3]},{v.pose[4],v.pose[5],v.pose[6]}};
        w.mProjectile=Enabled(i)?&shot:nullptr;
        w.mTarget.mType=2;w.mTarget.mPosition={v.goal[0],v.goal[1],v.goal[2]};
        w.mFiringRandomness=float(i%13);
        w.mAttributes.mDamage=v.damage;w.mAttributes.mDamageRadius=v.radius;
        if (Manual(i)) Check(!vm.Run("launch(weapon)","@launch"));
        else if (Trigger(i)) Check(!vm.Run("assert(select('#',weapon:FireWeapon())==0)","@fire"));
        else if (Scheduled(i)) Tick();
        else w.Fire();
        Show(w.mAimCounter);
        Show(U(sim.mDestroyed.size()));
        if (Expected(i)) {
            Check(service.ActiveCount()==1 && !sim.mDirty.Empty());
            auto* p=static_cast<Entity::DirtyLink*>(sim.mDirty.mPrev)->entity->AsProjectile();
            Check(p && p->mAttributes.mBlueprint==&shot);
            auto id=p->mConstant.mEntity;
            Check(db.Find(id)==p);
            Show(id.value);Poses(&p->mPendingCoords,7);Poses(&p->mVelocity,3);
            Show(Bits(p->mDamage));Show(Bits(p->mDamageRadius));
            if (Scheduled(i) && sim.mDestroyed.empty()) {
                for (U tick=0;tick<3;++tick) {
                    sim.mTick=int(v.tick+tick);
                    sim.mStage958.Tick();
                    Show(U(p->mLastTick));Show(Bits(p->mImpactTime));Show(U(p->mImpactKind));
                    Poses(&p->mPendingCoords,7);
                    p->ApplyPending();
                }
                Check(!vm.Run("assert(shot.impact=='Air' or shot.impact=='Underwater')","@impact"));
            }
            Check(service.Retire(*p));
            db.Update();
            sim.mStage958.Tick();
            Check(!db.Find(id));
        }
        Check(!service.ActiveCount() && !lua_gettop(L) && sim.mDirty.Empty());
        lua_getglobal(L,"result");std::printf("[%s]",lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace projlaunch
int main(int argc,char** argv) { return projlaunch::Cases<projlaunch::Native>(argc,argv); }