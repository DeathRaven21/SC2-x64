#pragma once
#include "constructionmaps_fixture.h"
#include "blueprint_types.h"
#include "sti_unit_constant.h"
#include "../src/moho/AiConstructionMaps.h"
#include "../src/moho/AiConstructionUtility.h"

namespace constructionmaps {
using namespace Moho;
using Utility=AiConstructionUtility;
struct Maps : unit64::Setup {
    unit64::AttributesSetup attrs{*this};
    gpg::RType *vec,*names;
    Maps() {
        CONSTRUCTION_RegisterMaps();
        CONSTRUCTION_RegisterMaps();
        gpg::SER_RunHelpers();
        vec=bptest::Describe<decltype(Utility::mBuildingTypeToId)>();
        names=bptest::Describe<decltype(Utility::mTemplates)>();
    }
    void Fill(Utility& m,Data d) {
        m.mBuildingIdToType=d.Buildings(27);
        auto& factions=m.mBuildingTypeToId;
        vec->IsIndexed()->SetCount(&factions,d.Factions()+2);
        factions.back().emplace("temporary","discarded on shrink");
        vec->IsIndexed()->SetCount(&factions,d.Factions());
        for (U j=0;j<d.Factions();++j) factions[j]=d.Buildings(j);
        m.mTemplates.clear();
        auto templates=d.Templates();
        auto insert=[&](auto& e){ m.mTemplates.emplace(e.first,e.second ? &attrs.unit:nullptr); };
        if (d.i%2) for (auto it=templates.rbegin();it!=templates.rend();++it) insert(*it);
        else for (auto& pair:templates) insert(pair);
    }
    void Verify(Utility& m,Data d) {
        Check(m.mBuildingIdToType==d.Buildings(27));
        auto& factions=m.mBuildingTypeToId;
        bptest::Lexical(vec,&factions);
        bptest::Lexical(names,&m.mTemplates);
        Check(vec->IsIndexed()->GetCount(&factions)==int(d.Factions()));
        for (U j=0;j<d.Factions();++j) {
            auto ref=vec->IsIndexed()->SubscriptIndex(&factions,j);
            Check(ref.mType==gpg::RTYPE_Of<Strings>() && ref.mObj==&factions[j] && factions[j]==d.Buildings(j));
        }
        auto expected=d.Templates();
        Check(m.mTemplates.size()==expected.size());
        for (auto& pair:m.mTemplates)
            Check(pair.second==(expected.at(pair.first) ? &attrs.unit:nullptr));
        auto rev=m.mTemplates.rbegin();
        for (auto it=expected.rbegin();it!=expected.rend();++it) Check((rev++)->first==it->first);
    }
};
} // namespace constructionmaps
