#include "materialize_native.h"
#include "../src/moho/UnitGifts.h"
#include "../src/moho/SimSpawn.h"
#include "unitgifts_fixture.h"

namespace materialize {
struct NativeGifts : Native,SimSpawnService {
    using Native::Native;
    struct Lookup : Rules {
        bool checkNull=false;
        RUnitBlueprint* bp=nullptr;
        RUnitBlueprint* FindUnit(const RResId& id) override {
            if (!checkNull) std::printf("[%s]",id.mName.c_str());
            return bp;
        }
    } lookup;
    Unit upgrade{&sim};
    Unit* ConstructUnit(const SUnitCreationData& request) override {
        Check(request.mBlueprint==&bp && request.mBuilder==&builder && request.mArmy==&army);
        Check(!request.mData.State());
        if (lookup.checkNull) return nullptr;
        float pose[7];
        std::memcpy(pose,&request.mPose,sizeof(pose));
        TraceCreation(pose,request.mMode,request.mFlag24,request.mFlag25,request.mFlag30);
        return &upgrade;
    }
    void Give(U i,U layer,const float* pose) {
        Check(!vm.Run(giftScript,"@gift"));
        if (i%7==5) Check(!vm.Run("builder.OnGiveUnitUpgrade=false","@disable"));
        if (i%11==5) Check(!vm.Run("upgrade.OnStopBeingBuilt=function() error('stop') end","@stop"));
        Attach(upgrade,"upgrade");
        sim.mSpawn=this;sim.mRules=&lookup;lookup.bp=&bp;
        army.SetIgnoreUnitCap(true);builder.mArmy=&army;
        builder.mVariable.mLayer=ELayer(layer);
        std::memcpy(&builder.mVariable.mTransform28,pose,28);
        auto& targets=builder.mUnitVariable.mUpgrades;
        targets.resize(5);
        for (U k=0;k<5;++k) {
            unit.mUnitVariable.mUpgrades[k]={bool(i&(1u<<k)),offered[k]};
            targets[k]={false,received[k]};
        }
        GiveUnitUpgrades(unit,builder);
        for (const auto& item:targets) Show(item.mUnknown00);
        if (!i) {
            // Exercise the native guard without making the original execute
            // its invalid null-pointer continuation.
            lookup.checkNull=true;
            unit.mUnitVariable.mUpgrades[0].mUnknown00=true;
            Check(!vm.Run("builder.OnGiveUnitUpgrade=function(s,u) nullGift=(u==nil) end","@nil"));
            GiveUnitUpgrades(unit,builder);
            Check(!vm.Run("assert(nullGift)","@nilcheck"));
            lookup.bp=nullptr;
            bool failed=false;
            try { GiveUnitUpgrades(unit,builder); }
            catch (const std::logic_error&) { failed=true; }
            Check(failed);
        }
        sim.mSpawn=nullptr;sim.mRules=&rules;
    }
};
} // namespace materialize
int main(int argc,char** argv) { return materialize::GiftCases<materialize::NativeGifts>(argc,argv); }
