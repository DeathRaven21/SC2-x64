#include "unit_transfer.h"
#include "transfercargo_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/UnitAttachment.h"

namespace transfer {
struct CargoRules : Rules {
    EntityCategory none;
    const EntityCategory& LookupCategory(const char*) const override { return none; }
};
struct Convoy : Driver {
    CargoRules empty;
    EntityDB index;
    Unit cargo[6];
    RUnitBlueprint* types[3]{&eng,&field,&reb};
    std::unique_ptr<CUnitMotion> motors[6];
    std::unique_ptr<CAiTransportImpl> before,after;
    std::shared_ptr<CAniSkel> skeleton=DefaultSkel();
    explicit Convoy(const CargoTrial& q) : Driver(q) {
        Check(!vm.Run(cargoScript,"@cargo"));
        sim.mRules=&empty;sim.mEntities=&index;
        builder.mUnknown1A1=builder.mVariable.mUnknown115=false;
        actor.mVariable.mUnknown115=false;
        actor.mArmy=&target;actor.mConstant.mBlueprint=&maker;
        maker.mGeneral.mCapCost=q.Denied(3)?5:1;
        target.SetIgnoreUnitCap(false);target.SetUnitCap(4);
        before=std::make_unique<CAiTransportImpl>(builder);
        after=std::make_unique<CAiTransportImpl>(actor);
        builder.mTransport=before.get();actor.mTransport=after.get();
        before->mLaunching={{-1,{}}};
        auto pose=std::make_shared<CAniPose>();
        pose->mSkeleton=skeleton.get();actor.mActor=std::make_unique<CAniActor>(pose,pose);
        for (U k=0;k<6;++k) {
            U j=k%3;
            auto& u=cargo[k];
            auto& type=*types[j];
            type.mFootprint=maker.mFootprint;type.mTransport.mStorageSize=j+1;
            type.mGeneral.mCapCost=q.Denied(j)?5:1;
            type.mEconomy.mEnergyValue=float(j+1);type.mEconomy.mMassValue=float(j+2);
            u.mSim=&sim;u.mConstant.mEntity.value=q.Id(j)+(k>=3?20:0);
            u.mArmy=k>=3?static_cast<Army*>(&target):&army;u.mConstant.mBlueprint=&type;
            u.mVariable.mTransform28={{1,0,0,0},{float(j+1),2,3}};
            u.mVariable.mLayer=LAYER_Land;
            u.mVariable.mUnknown115=k<3 && q.Killed(j);u.mUnknown1A1=k<3 && q.DestroyedCargo(j);
            u.mUnitVariable.mUnknown78[0]=tags[k];
            lua_getglobal(L,tags[k]);Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
            if (q.Mobile(j)) {
                motors[k]=std::make_unique<CUnitMotion>(u);u.mUnitMotion=motors[k].get();
                u.mUnitMotion->mVertical=VerticalMotion::Bottom;
            }
            if (k>=3) continue;
            if (q.Stored(j)) before->AddToStorage(u);
            else {
                u.mUnit77C.Set(&builder);
                Check(AttachUnit(u,builder,q.Parent(j),q.Child(j),{{1,0,0,0},{1,0,2}}));
            }
        }
    }
    ~Convoy() {
        builder.mTransport=actor.mTransport=nullptr;
        before.reset();after.reset();
        for (auto& u:cargo) u.mUnitMotion=nullptr;
        sim.mRules=&rules;sim.mEntities=nullptr;
    }
    Unit* ConstructUnit(const SUnitCreationData& d) override {
        Check(d.mArmy==&target && !d.mBuilder);
        if (d.mBlueprint==&maker) { Show(0xa03);return &actor; }
        for (U j=0;j<3;++j)
            if (d.mBlueprint==types[j]) { Show(0xa00+j);return cargo+3+j; }
        std::abort();
    }
    void MoveCargo(const CargoTrial& q) {
        auto* u=ChangeUnitArmy(sim,&builder,target);
        Check(u==(q.Denied(3)?nullptr:&actor));
        Show(!!u);Show(builder.IsDestroyed());
        Show(U(sim.mDestroyed.size()));
        for (auto* e:sim.mDestroyed) Show(e==&builder?99:e->mConstant.mEntity.value);
        for (auto* unit:{&builder,&actor}) Show(U(EntityChildren(*unit).size()));
        for (auto* p:{before.get(),after.get()}) {
            Show(p->mUsed);Show(U(p->mStored.mMembers.size()));
            for (auto* e:p->mStored.mMembers) Show(e->mConstant.mEntity.value);
            Show(U(p->mAttached.size()));
            for (auto& a:p->mAttached) Show(a.index);
        }
        for (auto& c:cargo) {
            Show(c.IsDestroyed());Show(c.mParent.Get()!=nullptr);Show(c.mUnit77C.Get()!=nullptr);
            Show(c.mParentBone);Show(c.mBone);Show(c.HasState(UNITSTATE_Attached));
            std::printf("[%s]",c.mUnitVariable.mUnknown78[0].c_str());
        }
    }
};
} // namespace transfer
int main(int argc,char** argv) { return transfer::CargoCases<transfer::Convoy>(argc,argv); }
