#include "../src/moho/AiBudgetArchive.h"
#include "budgettree_fixture.h"
#include <iterator>

namespace budgettree {
using namespace Moho;
struct Native {
    AiResourceValues values;
    AiResourceLinks links;
    AiResourceTypeManager targets[8];
    decltype(AiSkirmishResourceManager::mReservations) reservations;
    void Insert(U k,U n) {
        auto type=ESkirmishResourceType(n%10);
        Emit(values.emplace(ESkirmishResourceType(k),Amount(n)).second);
        Emit(links.emplace(EEconResource(k),targets+n%8).second);
        AiResourceReservation r{type,Amount(n+1),Amount(n+2),Amount(n+3),Amount(n+4)};
        Emit(reservations.emplace(k,r).second);
    }
    template<class Op> void Apply(U kind,Op fn) {
        if (!kind) fn(values);
        else if (kind==1) fn(links);
        else fn(reservations);
    }
    U Size(U kind) const {
        return U(!kind ? values.size():kind==1 ? links.size():reservations.size());
    }
    void Erase(U kind,U index) {
        Apply(kind,[&](auto& map) {
            auto next=map.erase(std::next(map.begin(),index));
            Emit(next==map.end());
            if (next!=map.end()) Emit(U(next->first));
        });
    }
    void Item(float value) { Emit(floats::Bits(value)); }
    void Item(AiResourceTypeManager* value) { Emit(U(value-targets)); }
    void Item(const AiResourceReservation& r) {
        Emit(U(r.mType));Item(r.mMassSlush);Item(r.mMass);Item(r.mEnergySlush);Item(r.mEnergy);
    }
    void Dump(U kind) {
        Emit(Size(kind));
        Apply(kind,[&](auto& map) {
            for (auto it=map.end();it!=map.begin();) {
                --it;
                Emit(U(it->first));Item(it->second);
            }
        });
    }
};
} // namespace budgettree

int main(int argc,char** argv) {
    return budgettree::Cases<budgettree::Native>(argc,argv);
}
