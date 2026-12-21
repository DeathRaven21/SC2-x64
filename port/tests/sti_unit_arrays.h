#pragma once
#include "sti_unit_info.h"
#include "stiunitarrays_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/STIUnitCollections.h"

namespace unit64 {
using namespace unitarrays;
struct Arrays {
    STIUnitWeapons& weapons;
    STIUnitAbilities& abilities;
    STIUnitUpgrades& upgrades;
    void* Address(U j) {
        void* data[]{static_cast<gpg::managed_fastvector<Weapon>*>(&weapons),
                     static_cast<gpg::managed_fastvector<Ability>*>(&abilities),
                     static_cast<gpg::managed_fastvector<Upgrade>*>(&upgrades)};
        return data[j];
    }
    void Reset() {
        weapons.ResetStorage();
        abilities.ResetStorage();
        upgrades.ResetStorage();
        Check(weapons.capacity()==1 && abilities.capacity()==1 && upgrades.capacity()==4);
        Check(weapons.IsInline() && abilities.IsInline() && upgrades.IsInline());
    }
};
struct Storage {
    STIUnitWeapons weapons;
    STIUnitAbilities abilities;
    STIUnitUpgrades upgrades;
    Arrays View() { return {weapons,abilities,upgrades}; }
};
struct ArraySetup : Setup {
    gpg::RType* vectors[3]{};
    ArraySetup() {
        STI_RegisterUnitCollections();
        STI_RegisterUnitCollections();
        gpg::SER_RunHelpers();
        Vector<Weapon>(0);
        Vector<Ability>(1);
        Vector<Upgrade>(2);
    }
    template<class T> void Vector(U j) {
        using V=gpg::managed_fastvector<T>;
        auto* t=vectors[j]=gpg::RTYPE_Of<V>();
        Check(t && t->IsIndexed() && t->mSize==sizeof(V) && t->mSerLoad && t->mSerSave);
        Check(t->GetName()==t->GetName());
        std::printf("%s %d\n",t->GetName(),t->mVersion);
    }
    void Resize(Arrays a,U n) {
        for (U j=0;j<3;++j) vectors[j]->IsIndexed()->SetCount(a.Address(j),n);
    }
    void Set(Arrays a,U i) {
        Resize(a,Count(i));
        for (U k=0;k<Count(i);++k) {
            Fill(a.weapons[k],Ordinal(i,k));
            Fill(a.abilities[k],Ordinal(i,k));
            Fill(a.upgrades[k],Ordinal(i,k));
        }
    }
    void VerifyArrays(Arrays a,U i) {
        for (U j=0;j<3;++j) {
            auto idx=vectors[j]->IsIndexed();
            Check(U(idx->GetCount(a.Address(j)))==Count(i));
            for (U k=0;k<Count(i);++k) {
                auto r=idx->SubscriptIndex(a.Address(j),int(k));
                void* expected[]{&a.weapons[k],&a.abilities[k],&a.upgrades[k]};
                Check(r.mType==types[j] && r.mObj==expected[j]);
            }
            bptest::Lexical(vectors[j],a.Address(j));
        }
        std::printf("%u %u %u\n",U(a.weapons.capacity()),U(a.abilities.capacity()),U(a.upgrades.capacity()));
        for (U k=0;k<Count(i);++k) {
            Verify(a.weapons[k],Ordinal(i,k));
            Verify(a.abilities[k],Ordinal(i,k));
            Verify(a.upgrades[k],Ordinal(i,k));
        }
    }
};
} // namespace unit64
