#include "../src/moho/Prop.h"
#include "../src/moho/Unit.h"
#include "../src/moho/SimArmy.h"
#include "entityflags_fixture.h"

namespace entityflags {
using namespace Moho;
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    Entity plain;
    Prop prop;
    Unit unit;
    Army army;
    Entity* e=nullptr;
    void Set(int kind,U index,bool missing,U flags,bool building,U offset,U* bits,U n) {
        e=kind==0?&plain:kind==1?static_cast<Entity*>(&unit):&prop;
        army.mConstant.mIndex=index;
        e->mArmy=missing?nullptr:&army;e->mVariable.mUnknown18=int(flags);
        e->mVariable.mUnknown114=building;
        auto& set=army.mVariable.mSets[1];set.mFirstWord=offset;
        set.mWords.ResetStorage();set.mWords.InsertRange(set.mWords.end(),bits,bits+n);
    }
    U Index() const { return e->ArmyIndex(); }
    bool IsProp() const { return e->AsProp()==&prop; }
    bool IsBuilding() const { return e->IsBeingBuilt(); }
    bool Flag(U i) const { return e->HasFlag(i); }
    bool Ally(U i) const { return army.IsAlly(i); }
};
} // namespace entityflags

int main(int argc,char** argv) { return entityflags::Cases<entityflags::Native>(argc,argv); }
