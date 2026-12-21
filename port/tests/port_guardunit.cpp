#include "../src/moho/CommandQueue.h"
#include "../src/moho/Unit.h"
#include "guardunit_fixture.h"

namespace guardunit {
using namespace Moho;
struct Formation : IFormationInstance {
    U id;
    explicit Formation(U i):id(i) {}
    ~Formation() override { Show(0xf0+id); }
};
struct Actors {
    Unit units[n];
    void Init(U j,U id) { units[j].mConstant.mEntity.value=id; }
    void Form(U j) {
        auto& p=units[j].mGuardFormation;
        if (!p) p=std::make_unique<Formation>(j);
    }
    void Direct(U j) {
        auto* v=j<n ? units+j : nullptr;
        Form(0);units[0].AddGuard(v);units[0].AddEscort(v);
        Show(U(units[0].mGuards.mMembers.size()));Show(U(units[0].mEscorts.mMembers.size()));
        Form(0);units[0].RemoveGuard(v);units[0].RemoveEscort(v);
    }
    void Release(U j) { units[j].RemoveGuard(nullptr); }
    void Front(U kind) {
        CUnitCommandQueue q;
        CUnitCommand c;
        if (kind>0) units->mCommandQueue=&q;
        if (kind>1) q.mCommands.emplace_back(kind>2?&c:nullptr);
        if (kind>3) c.mUnit.Set(units+1);
        Show(units->FirstCommandUnit()==units+1);
        units->mCommandQueue=nullptr;
        q.mCommands.clear();
    }
    void Set(U i,U j,bool guard) {
        units[i].mUnknown9B2=false;
        auto* v=j<n ? units+j : nullptr;
        if (guard) units[i].SetGuardTarget(v);
        else units[i].SetEscortTarget(v);
        Check(units[i].mUnknown9B2);
    }
    void Dump() {
        for (auto& a:units) {
            for (auto* p:{a.GuardTarget(),a.EscortTarget()}) Show(p?p->GetId().value:0);
            Show(bool(a.GuardFormation()));
            for (auto* set:{&a.mGuards,&a.mEscorts}) {
                Show(U(set->mMembers.size()));
                for (auto* e:set->mMembers) Show(e->mConstant.mEntity.value);
            }
        }
    }
};
} // namespace guardunit

int main(int argc,char** argv) {
    using namespace guardunit;
    Unit survivor;
    {
        Unit temporary;
        survivor.mConstant.mEntity.value=1;
        temporary.mConstant.mEntity.value=2;
        temporary.SetGuardTarget(&survivor);temporary.SetEscortTarget(&survivor);
        survivor.SetGuardTarget(&temporary);survivor.SetEscortTarget(&temporary);
    }
    Check(survivor.mGuards.mMembers.empty() && survivor.mEscorts.mMembers.empty());
    Check(!survivor.GuardTarget() && !survivor.EscortTarget());
    return Run<Actors>(argc,argv);
}
