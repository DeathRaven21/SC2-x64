#include "blueprint_types.h"
#include "projshell_fixture.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"

namespace projshell {
using namespace Moho;
struct Native {
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 55; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    struct Listener final : ManyToOneListener<EProjectileImpactEvent> {
        void OnEvent(EProjectileImpactEvent) override { std::abort(); }
    } listener;
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    Entity source;
    RProjectileBlueprint bp{"shell",&spec};
    gpg::RType* type=nullptr;
    Native() {
        sim.mOccupancy=&map;
        Projectile::RegisterReflection();
        gpg::SER_RunHelpers();
        type=bptest::Describe<Projectile>();
        Check(type->mFields.size()==3 && !Projectile::InstanceCount());
    }
    void Step(U i) {
        ScopedWeakPtr<Projectile> ref;
        {
            Projectile p(sim);
            ref.Set(&p);
            bptest::CheckObject(&p,type);
            Check(ref.Get()==&p && p.AsProjectile()==&p && p.mSim==&sim);
            Check(p.mSpatial->entry->Flags()==0x400 && !p.mDirty.Empty());
            Check(Projectile::InstanceCount()==1 && !p.mListener.Get() && !p.mThread);
            Check(p.mBounceVelDamp==.5f && p.mImpactTime==-1 && p.mImpactKind==3);
            Check(p.mTarget.mType==1 && !p.mTarget.mEntity.Get() && p.mTarget.mBone==-1);
            Check(!p.mVelocity.x && !p.mVelocity.z && !p.mPendingVelocity.y && !p.mDamageType.size());
            Check(!p.mCollideSurface && !p.mHasPendingVelocity && !p.mVelocityAlign);
            Check(p.Attributes().mMaxZigZag==-1 && p.Attributes().mDetonateBelowHeight==-1);
            auto base=reinterpret_cast<char*>(&p);
            Check(base+type->mFields[0].mOffset==reinterpret_cast<char*>(&p.mDamage));
            Check(base+type->mFields[1].mOffset==reinterpret_cast<char*>(&p.mDamageRadius));
            if (i&1) p.mArmy=&army;
            if (i&2) p.mConstant.mBlueprint=&bp;
            if (i&4) p.mLauncher.Set(&source);
            if (i&8) p.mImpactEntity.Set(&source);
            if (i&16) p.mDamageType="a long damage type name";
            if (i&32) p.mListener.Set(&listener);
            p.mCollideFriendly=i&64;
            p.mRotationalVelocity.x=float(int(i)-83)*.125f;
            SCommandTarget target;
            target.mType=int(i%3);
            target.mPosition.z=float(i)*-1.5f;
            target.mBone=int(i)-8;
            target.mMobile=i&4;
            if (i&128) target.mEntity.Set(&source);
            p.SetTarget(target);
            if (i&256) p.SetTarget(p.mTarget);
            Print(i,p.GetArmy()==&army,p.GetProjectileBlueprint()==&bp,
                  p.Launcher()==&source,p.mImpactEntity.Get()==&source,p.CollidesFriendly(),
                  floats::Bits(p.RotationalVelocityX()),U(p.mTarget.mType),p.mTarget.mEntity.Get()==&source,
                  floats::Bits(p.mTarget.mPosition.z),U(p.mTarget.mBone),p.mTarget.mMobile);
        }
        Check(!source.mWeakHead && !listener.mWeakHead && !ref.Get());
        Check(!Projectile::InstanceCount() && sim.mDirty.Empty());
    }
};
}
int main(int argc,char** argv) { return projshell::Cases<projshell::Native>(argc,argv); }
