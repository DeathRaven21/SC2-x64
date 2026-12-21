#pragma once
#include "sti_unit_constant.h"
#include "sti_strings.h"
#include "blueprint_types.h"
#include "../constructionmaps_fixture.h"

namespace constructionmaps {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Reader;
using bvser32::Writer;
namespace raw=sti32::strings;
struct Utility {
    U words[13]{};
    Utility() { Check(Call(0x90b370,{},{P(this)})==P(this)); }
    ~Utility() { Call(0x90b9f0,{},{P(this)}); }
    Utility(const Utility&)=delete;
};
static_assert(sizeof(Utility)==0x34);
struct Maps : unit32::Setup {
    unit32::AttributesSetup attrs{*this};
    U vec,names,index,strings;
    Maps() {
        strings=raw::Register();
        Call(0x65c690);
        for (U f:{0x1083b90,0x1083bb0,0xb661b0}) Call(f);
        vec=bptest::Describe(0x15632a8,16);
        names=bptest::Describe(0x15634d0,12);
        Check(vec==Call(0x911830) && names==Call(0x911850));
        bptest::ReleaseType(vec);
        bptest::ReleaseType(names);
        index=Call(Slot(vec,6),{0,vec});
        Check(index==vec+100);
    }
    ~Maps() {
        for (U f:{0x10b62f0,0x10b6320,0x10b6380,0x10b63e0}) Call(f);
        raw::Finish();
    }
    static raw::RawMap& At(U addr) { return *reinterpret_cast<raw::RawMap*>(addr); }
    raw::RawMap& Get(U v,U j) {
        U ref[2]{};
        Call(Slot(index,0),{0,index},{P(ref),v,j});
        Check(ref[0]==Word(v+4)+12*j && ref[1]==strings);
        return At(ref[0]);
    }
    void Fill(U m,Data d) {
        auto& ids=At(m+8);
        for (auto& pair:d.Buildings(27)) raw::Insert(ids,pair,true);
        U v=m+0x14;
        Call(Slot(index,2),{0,index},{v,d.Factions()+2});
        raw::Insert(Get(v,d.Factions()+1),{"temporary","discarded on shrink"},true);
        Call(d.i%2 ? 0x90d160 : Slot(index,2),{0,index},{v,d.Factions()});
        for (U j=0;j<d.Factions();++j)
            for (auto& pair:d.Buildings(j)) raw::Insert(Get(v,j),pair,true);
        auto templates=d.Templates();
        auto insert=[&](auto& entry) {
            struct Pair { reftest::Text key; U bp; } value;
            value.key.assign(entry.first.data(),entry.first.size());
            value.bp=entry.second ? P(attrs.object):0;
            U result[2]{};
            Check(Call(0x90e4e0,{},{m+0x24,P(result),P(&value)})==P(result));
            Check((result[1]&255) && Word(result[0]+40)==value.bp);
        };
        if (d.i%2) for (auto it=templates.rbegin();it!=templates.rend();++it) insert(*it);
        else for (auto& entry:templates) insert(entry);
    }
    void Verify(U m,Data d) {
        raw::Verify(At(m+8),d.Buildings(27));
        U v=m+0x14,t=m+0x24;
        bptest::Lexical(vec,v);
        bptest::Lexical(names,t);
        Check(Call(Slot(index,1),{0,index},{v})==d.Factions() && Call(0x90d1b0,{v})==d.Factions());
        for (U j=0;j<d.Factions();++j) raw::Verify(Get(v,j),d.Buildings(j));
        auto expected=d.Templates();
        U head=Word(t+4),node=Word(head);
        Check(Word(t+8)==expected.size());
        for (auto& pair:expected) {
            Check(node!=head && raw::Text(node+12)==pair.first);
            Check(Word(node+40)==(pair.second ? P(attrs.object):0));
            Call(0x90f5f0,{0,0,P(&node)});
        }
        Check(node==head);
        for (auto it=expected.rbegin();it!=expected.rend();++it) {
            Call(0x90f590,{0,0,P(&node)});
            Check(node!=head && raw::Text(node+12)==it->first);
        }
    }
};
} // namespace constructionmaps
