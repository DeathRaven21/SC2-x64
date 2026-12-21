#pragma once
#include "skirm_resource.h"
#include "entity_category.h"
#include "../skirmdemand_fixture.h"

namespace demand {
using Category=category32::Category;
struct Original : skirmres::Original {
    static inline Original* current=nullptr;
    std::string trace;
    U rulesTable[52]{},rules=P(rulesTable),armyTable[2]{},army[0x300/4]{P(armyTable)};
    alignas(8) U factory[0x5c0/4]{},bp[Count][0x528/4]{},factoryUnits[3][0x780/4]{};
    U abilities[3][2][0x38/4]{},abilityBp[2][0x2c0/4]{},excluded=0;
    static U __thiscall GetSim(void*) { return P(current->sim); }
    static U __thiscall At(void*,U ordinal) {
        current->trace+=std::to_string(ordinal)+",";
        for (U j=0;j<Count;++j) if (ordinal==Ordinals[j]) return P(current->bp[j]);
        std::abort();
    }
    static U __thiscall Find(void*,stats32::Text* text) {
        current->trace+=std::string(text->c_str())+",";
        for (U j=0;j<Count;++j) if (std::strcmp(text->c_str(),Names[j])==0) return P(current->bp[j]);
        std::abort();
    }
    static U __thiscall Parse(void*,Category* c,const char* name) {
        Check(!std::strcmp(name,"UPGRADEMODULE, ENGINEER"));
        current->Set(*c,current->excluded);
        return P(c);
    }
    void Set(Category& c,U mask) {
        c.Init();c.helper=P(&rules);
        for (U j=0;j<Count;++j) if (mask&(1u<<j)) c.Add(Ordinals[j]);
    }
    Category& Allowed() { return *reinterpret_cast<Category*>(P(army)+0x1c0); }
    Category& Buildable() { return *reinterpret_cast<Category*>(P(factory)+0x578); }
    static void Text(U* storage,const char* value) {
        auto& text=*reinterpret_cast<stats32::Text*>(storage);
        text.size=std::strlen(value);text.capacity=15;
        Check(text.size<=text.capacity);
        std::memcpy(text.small,value,text.size+1);
    }
    explicit Original(Trial t) {
        current=this;
        rulesTable[7]=P(reinterpret_cast<void*>(At));
        rulesTable[15]=P(reinterpret_cast<void*>(Find));
        rulesTable[51]=P(reinterpret_cast<void*>(Parse));
        armyTable[1]=P(reinterpret_cast<void*>(GetSim));
        sim[0x8cc/4]=P(&rules);
        Set(Allowed(),t.Allowed());
        Set(Buildable(),t.Buildable());
        excluded=t.Excluded();
        army[0x204/4]=Bits(t.Boost());
        army[0x208/4]=Bits(t.Factor());
        for (U j=0;j<Count;++j) {
            auto* b=bp[j];
            b[1]=P(&rules);
            Text(b+2,Names[j]);
            b[0x5c/4]=Ordinals[j];
            b[0x504/4]=Bits(t.Time(j));
            b[0x520/4]=Bits(t.Energy(j));
            b[0x524/4]=Bits(t.Mass(j));
        }
        for (U k=0;k<2;++k) {
            Text(abilityBp[k]+0x64/4,k ? "convertenergyid":"convertenergy");
            abilityBp[k][0x190/4]=Bits(t.Conversion(k));
            abilityBp[k][0x2b0/4]=Bits(t.Cooldown(k));
        }
        for (U j=0;j<3;++j) {
            auto* u=factoryUnits[j];
            u[0]=0x13759e4;
            u[0x198/4]=Id(j);
            u[0x19c/4]=P(factory);
            u[0x1b0/4]=P(army);
            auto* a=u+0x690/4;
            a[0x5c/4]=Bits(t.ProductionE(j));
            a[0x60/4]=Bits(t.ProductionM(j));
            a[0x68/4]=Bits(t.Speed(j));
            a[0x84/4]=Bits(t.ScaleE(j));
            a[0x88/4]=Bits(t.ScaleM(j));
            u[0x5b8/4]=P(abilities[j]);
            u[0x5bc/4]=u[0x5b8/4]+t.AbilityCount(j)*0x38;
            for (U k=0;k<t.AbilityCount(j);++k)
                abilities[j][k][1]=P(abilityBp[t.Ability(j,k)]);
        }
    }
    ~Original() { Allowed().Reset(); Buildable().Reset(); }
    void Estimate(Trial t) {
        U mass=0,energy=0;
        Call(0x90b430,{},{P(army),P(factory),P(&mass),P(&energy),Bits(t.ScaleM(2)),
                           Bits(t.ScaleE(2)),Bits(t.Speed(2))});
        Value(mass);Value(energy);
    }
    void Show() {
        U mass=0,energy=0;
        for (U f:{0x9557f0,0x955b80}) {
            Call(f,{m},{P(&mass),P(&energy)});
            Value(mass);Value(energy);
        }
    }
    void Add(U j) {
        for (U f:{0x955660,0x955840}) Call(f,{P(factoryUnits[j]),0,0,0,m});
    }
    void Remove(U j) {
        for (U f:{0x955680,0x955860}) Call(f,{P(factoryUnits[j]),0,0,0,0,m});
    }
};
} // namespace demand
