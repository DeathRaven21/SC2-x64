#include "../src/moho/DebugWeapons.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "blueprint_types.h"
#include "debugweapons_fixture.h"

namespace debugweapons {
using namespace Moho;
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Attacker : IAiAttacker {
    unsigned count=0;
    mutable unsigned calls=0;
    mutable UnitWeapon weapons[slots];
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { return count; }
    UnitWeapon* WeaponAt(unsigned i) const override { ++calls; Check(i<count); return weapons+i; }
};
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    Sim sim;
    EntityDB db;
    Army army;
    RUnitBlueprint body{"unit",&spec};
    std::unique_ptr<RWeaponBlueprint> names[slots],arcs[slots];
    Attacker attacker;
    Unit first{&sim},second{&sim},excluded{&sim};
    static void Init() {
        RegisterWeaponsOverlay();
        auto* t=static_cast<RDebugOverlayClass*>(bptest::Describe<RDebugWeapons>());
        bptest::CheckObject(t,gpg::RTYPE_Of<RDebugOverlayClass>());
        bptest::Constructors<RDebugWeapons>();
        auto null=gpg::REF_MakeDynamic(static_cast<RDebugWeapons*>(nullptr));
        Check(!null.mObj && null.mType==t);
        std::printf("%s|%s\n",t->Label(),t->Help());
    }
    explicit Native(const Case& c) {
        floats::Print(double(draw::Sine(c.rotation[1])));
        army.mVariable.mPlayerColor=c.color;
        sim.mEntities=&db;
        attacker.count=c.count;
        for (unsigned i=0;i<c.count;++i) {
            auto& w=attacker.weapons[i];
            const auto& input=c.weapons[i];
            names[i]=std::make_unique<RWeaponBlueprint>("label",&spec);
            arcs[i]=std::make_unique<RWeaponBlueprint>("arc",&spec);
            names[i]->mLabel=input.label;
            body.mResolvedWeapons.push_back(names[i].get());
            arcs[i]->mHeadingArcCenter=input.center;
            arcs[i]->mHeadingArcRange=input.range;
            w.mBlueprint=arcs[i].get();
            w.mAttributes.mOffset=input.offset;
            w.mAttributes.SetMinRadius(input.minimum);
            w.mAttributes.SetMaxRadius(input.maximum);
            w.mEnabled=input.enabled;
        }
        auto add=[&](Unit& u,unsigned id,bool active) {
            u.mArmy=&army;
            u.mConstant.mEntity.value=id;
            u.mConstant.mBlueprint=&body;
            u.mVariable.mTransform28.rotation={c.rotation[0],c.rotation[1],c.rotation[2],c.rotation[3]};
            u.mVariable.mTransform28.position=c.position;
            if (id==1) u.mVariable.mTransform28.position.x+=9;
            if (active) u.mAttacker=&attacker;
            Check(db.Index(u));
        };
        add(second,0x123456,c.active);
        add(first,1,c.twice);
        add(excluded,0x10000000,true);
    }
    void Draw() {
        RDebugWeapons listener;
        listener.BeatComplete(sim);
        Check(bool(sim.mPendingRequest));
        auto& q=*sim.mPendingRequest;
        Show(attacker.calls,q.lines.data(),unsigned(q.lines.size()),q.labels.data(),unsigned(q.labels.size()));
    }
    ~Native() {
        for (Unit* u:{&first,&second,&excluded}) {
            db.Unindex(*u);
            u->mAttacker=nullptr;
        }
    }
    static void Finish() {}
};
} // namespace debugweapons
int main(int argc,char** argv) { return debugweapons::Run<debugweapons::Native>(argc,argv); }
