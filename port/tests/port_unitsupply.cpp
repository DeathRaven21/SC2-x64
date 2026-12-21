#include "unit_methods.h"
#include "unitsupply_fixture.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitSupplyLua.h"

namespace unitsupply {
using namespace unitmethods64;
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    UnitSupplyBindings methods{game.groups,&sim};
    Unit actor;
    CUnitMotion motion{actor};
    RUnitBlueprint bp{"actor",&rules},target{"target",&rules};
    EntityCategory* cats[3]{&game.army.mVariable.mCategories[1],&bp.mEconomy.mBuildable,
                            &actor.GetAttributes().mCategory};
    Native() {
        gpg::SER_RunHelpers();
        game.Describe("SetFuelRatio","moho.entity_methods",true);
        game.Initialize(init);
        Check(UnitMethods().Get(game.L).Push());
        lua_setglobal(game.L,"unit_methods");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        actor.mArmy=&game.army;
        actor.mConstant.mBlueprint=&bp;
        actor.mUnitMotion=&motion;
        rules.reply=&target;
    }
    ~Native() { actor.mUnitMotion=nullptr; }
    void Play(const Trial& t) {
        target.mBlueprintOrdinal=int(t.ordinal);
        for (U j=0;j<3;++j) {
            auto& c=*cats[j];
            c=EntityCategory{};
            c.mHelper.mRules=&rules;
            c.mSet.Add(244+j);
            if (t.mask>>j&1) c.mSet.Add(t.ordinal);
        }
        motion.mFuelUseTime=t.use;
        actor.mUnitVariable.mUnknown2C[0]=t.ratio;
        aibrain64::Run(game.vm,"sample()");
        std::puts(Result(game.vm).c_str());
        std::printf("%s %08x %08x\n",rules.lookup.c_str(),floats::Bits(motion.mFuelUseTime),
                    floats::Bits(actor.mUnitVariable.mUnknown2C[0]));
    }
};
} // namespace unitsupply
int main(int argc,char** argv) { return unitsupply::Run<unitsupply::Native>(argc,argv); }
