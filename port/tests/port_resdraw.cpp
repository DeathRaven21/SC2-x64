#include "../src/moho/AiSkirmishResourceManager.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "resdraw_fixture.h"

namespace resdraw {
using namespace Moho;
struct Army : SimArmy {
    Sim* sim=nullptr;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
    CEconomy* GetEconomy() override { return nullptr; }
};
struct Native {
    Army army;
    CAiBrain brain;
    Sim owner,display;
    Unit units[4];
    AiSkirmishResourceManager m{owner};
    Native() {
        army.sim=&display;
        brain.mArmy=&army;
        for (U i=0;i<4;++i) units[i].mConstant.mEntity={Id(i)};
    }
    void Add(U key,U r,float pct,float cap) { m.AddType(ESkirmishResourceType(key),EEconResource(r),pct,cap); }
    void Credit(float v,U key,U r) { m.Credit(v,ESkirmishResourceType(key),EEconResource(r)); }
    void Reserve(U j,float mass,float energy,U key) {
        m.Reserve(units[j],mass,energy,ESkirmishResourceType(key));
    }
    void Release(U j) { m.Release(units[j]); }
    void Draw() { m.DrawResourceData(brain); }
    void Dump() {
        for (auto& item:display.PendingDraw().screenText)
            Text(Bits(item.origin.x),Bits(item.origin.y),item.text.c_str(),item.height,item.color);
        Check(owner.PendingDraw().screenText.empty());
    }
};
} // namespace resdraw

int main(int argc,char** argv) {
    Moho::SKIRMISH_RegisterEnums();
    return resdraw::Cases<resdraw::Native>(argc,argv);
}
