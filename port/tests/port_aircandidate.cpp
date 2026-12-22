#include "aircandidate_fixture.h"
#include "../src/moho/PlatoonNeuralCandidate.h"
#include "../src/moho/Unit.h"

namespace candidate {
using namespace Moho;
struct Native {
    Unit targets[13];
    NeuralCandidates v;
    explicit Native(U capacity) { v.reserve(capacity); }
    void Insert(U at,U seed,bool alias) {
        NeuralCandidate item;
        item.point={Value(seed,0),Value(seed,1),Value(seed,2)};
        U group=0;
        for (auto* list:{&item.inputs,&item.outputs,&item.stats}) {
            for (U k=0;k<Count(seed,group);++k) list->push_back(Value(seed+7*group,k+1));
            ++group;
        }
        auto& members=item.targets.mMembers;
        for (U k=0;k<Count(seed,3);++k) {
            Entity* e=&targets[Id(seed,k)];
            members.InsertRange(members.end(),&e,&e+1);
        }
        NeuralCandidate copy(item);
        members.ResetStorage();
        Check(members.capacity()==4 && members.empty());
        InsertNeuralCandidate(v,at,alias?v.back():copy);
    }
    void Report(U n) const {
        Check(v.size()==n);
        Show(U(v.capacity()));
        for (const auto& c:v) {
            Check(c.targets.Link().Empty());
            U group=0;
            float xyz[]{c.point.x,c.point.y,c.point.z};
            for (auto* list:{&c.inputs,&c.outputs,&c.stats}) {
                Show(Bits(xyz[group++]));
                Show(U(list->size()));
                for (float x:*list) Show(Bits(x));
            }
            Show(U(c.targets.mMembers.size()));
            for (auto* e:c.targets.mMembers) Show(U(static_cast<Unit*>(e)-targets));
        }
    }
    static void Limits() {
        try { SimVectorCount<0x68>(0x02762763); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long"));
            return;
        }
        Check(false);
    }
};
} // namespace candidate
int main(int argc,char** argv) { return candidate::Run<candidate::Native>(argc,argv); }
