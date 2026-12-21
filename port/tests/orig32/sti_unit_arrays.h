#pragma once
#include "sti_unit_info.h"
#include "blueprint_types.h"
#include "../stiunitarrays_fixture.h"

namespace unit32 {
using namespace unitarrays;
struct alignas(8) Arrays {
    U weapons[0x140/4],abilities[0x48/4],upgrades[0x90/4];
    U Address(U j) {
        U* data[]{weapons,abilities,upgrades};
        return P(data[j]);
    }
    void Init() {
        Check(Call(0x68cc90,{},{P(weapons)})==P(weapons));
        Check(Call(0x68cd20,{P(abilities)})==P(abilities));
        Check(Call(0x68cd40,{P(upgrades)})==P(upgrades));
    }
    void Reset(U i=0) {
        U f[]{0x620b70,0x620bc0,0x620bd0};
        Call(f[i%3],{0,0,0,0,0,P(weapons)});
        Call(0x620be0+48*(i%3),{0,0,0,0,P(abilities)});
        Call(0x620c70+48*(i%3),{0,0,0,0,P(upgrades)});
        for (U j=0;j<3;++j) {
            auto p=Address(j);
            Check(Word(p)==p+16 && Word(p+4)==Word(p) && Word(p+12)==Word(p));
        }
        Check(weapons[2]==P(weapons)+0x140 && abilities[2]==P(abilities)+0x48 && upgrades[2]==P(upgrades)+0x90);
    }
    void Copy(Arrays& v) {
        constexpr U ctors[]{0x61e7f0,0x61ecc0,0x61f0d0};
        for (U j=0;j<3;++j) Check(Call(ctors[j],{0,0,v.Address(j)},{Address(j)})==Address(j));
    }
    void Assign(Arrays& v) {
        Check(Call(0x61e7e0,{P(v.weapons),P(weapons)})==P(weapons));
        Check(Call(0x61ecb0,{P(v.abilities),0,0,0,P(abilities)})==P(abilities));
        Check(Call(0x61f0c0,{P(v.upgrades),0,0,0,P(upgrades)})==P(upgrades));
    }
    Weapon& W(U k) { return reinterpret_cast<Weapon*>(weapons[0])[k]; }
    Ability& A(U k) { return reinterpret_cast<Ability*>(abilities[0])[k]; }
    Upgrade& B(U k) { return reinterpret_cast<Upgrade*>(upgrades[0])[k]; }
};
static_assert(sizeof(Arrays)==0x218);

struct ArraySetup : Setup {
    U vectors[3]{},indices[3]{};
    ArraySetup() {
        constexpr U descriptors[]{0x153e6d4,0x153e70c,0x153e744};
        constexpr U load[]{0x616be0,0x616dc0,0x616fd0};
        constexpr U save[]{0x616cf0,0x616f10,0x617100};
        for (U j=0;j<3;++j) {
            Call(0x106bbe0+32*j);
            auto t=vectors[j]=Lookup(descriptors[j]);
            Check(t==0x1938eb0-104*j && Word(t+8)==16 && Word(t+12)==1);
            Check(t==Call(0x61a9a0+32*j) && t==Call(0x61aa00+32*j));
            Check(Word(t+28)==load[j] && Word(t+20)==save[j]);
            Check(bptest::Name(t)==bptest::Name(t));
            auto idx=indices[j]=Call(Slot(t,6),{0,t});
            Check(idx==t+100 && !Call(Slot(t,6)));
            bptest::ReleaseType(t);
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});
            tmp[0]=Word(t);
            Call(0x6192c0+64*j,{0,0,0,0,P(tmp)});
            Check(tmp[0]==0x131f4a4);
            std::printf("%s %d\n",bptest::Name(t),Word(t+12));
        }
    }
    ~ArraySetup() {
        for (U j=3;j--;) {
            Call(0x10a4010-48*j);
            Call(0x10a4160-96*j);
            Check(Word(vectors[j])==0x131f4a4);
        }
    }
    void Resize(Arrays& a,U n) {
        for (U j=0;j<3;++j) Call(Slot(indices[j],2),{0,indices[j]},{a.Address(j),n});
    }
    void Set(Arrays& a,U i) {
        Resize(a,Count(i));
        for (U k=0;k<Count(i);++k) {
            Fill(a.W(k),Ordinal(i,k));
            Fill(a.A(k),Ordinal(i,k));
            Fill(a.B(k),Ordinal(i,k));
        }
    }
    void VerifyArrays(Arrays& a,U i) {
        for (U j=0;j<3;++j) {
            U p=a.Address(j),idx=indices[j];
            Check(Call(Slot(idx,1),{0,idx},{p})==Count(i));
            U ptr[]{0x61e700,0x61eb90,0x61efc0};
            for (U q=0;q<4;++q) Check(Call(ptr[j]+16*q,{p})==Word(p+(q%2)*4));
            for (U k=0;k<Count(i);++k) {
                U ref[2]{};
                Check(Call(Slot(idx,0),{0,idx},{P(ref),p,k})==P(ref));
                Check(ref[1]==types[j] && ref[0]==Call(0x617290+16*j,{k,p,p}));
                if (j) Check(ref[0]==Call(j==1 ? 0x616960 : 0x616a50,{k,p,p}));
            }
            bptest::Lexical(vectors[j],p);
        }
        Check(Call(0x61c2f0,{P(a.weapons)})==Count(i));
        Check(Call(0x61bca0,{P(a.abilities)})==Count(i));
        Check(Call(0x61bc30,{0,P(a.upgrades)})==Count(i));
        std::printf("%u %u %u\n",Call(0x61bf00,{P(a.weapons)}),Call(0x61b840,{P(a.abilities)}),Call(0x61b550,{0,P(a.upgrades)}));
        for (U k=0;k<Count(i);++k) {
            Verify(a.W(k),Ordinal(i,k));
            Verify(a.A(k),Ordinal(i,k));
            Verify(a.B(k),Ordinal(i,k));
        }
    }
};
} // namespace unit32
