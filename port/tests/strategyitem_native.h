#pragma once
#include "strategyitem_fixture.h"
#include "conditionitem_native.h"
#include "blueprint_types.h"
#include "../src/moho/AiItemArchive.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/CAiBrain.h"

namespace strategyitem {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Row=std::vector<unsigned>;
using Groups=std::vector<Row>;
using Item=AiSkirmishItem;
struct Data {
    conditionitem::Catalog spec;
    CAiBrain brain;
    void Fill(Item& item,Plan d) {
        item.mBrain=d.Brain()?&brain:nullptr;
        item.mName=d.Name();
        item.mBaseName=d.Base();
        item.mBlueprint=d.Spec()?&spec.bp:nullptr;
        item.mValid=d.Valid();
        item.mShared=d.Shared();
        item.mPriority=d.Priority();
        item.mStarts=d.Starts();
        item.mCount=d.Instances();
        auto& rows=item.mConditions;
        auto* index=RTYPE_Of<Groups>()->IsIndexed();
        index->SetCount(&rows,5);
        rows[0]={1,2};
        index->SetCount(&rows,d.Count());
        Require(index->GetCount(&rows)==int(d.Count()));
        for (U j=0;j<d.Count();++j) {
            auto row=index->SubscriptIndex(&rows,int(j));
            Require(row.mObj==&rows[j] && row.mType==RTYPE_Of<Row>());
            rows[j].resize(d.Width(j));
            for (U k=0;k<d.Width(j);++k) rows[j][k]=d.Value(j,k);
        }
    }
    void Check(const Item& item,Plan d) {
        Require(item.mBrain==(d.Brain()?&brain:nullptr) && item.mBlueprint==(d.Spec()?&spec.bp:nullptr));
        Require(item.mName==d.Name() && item.mBaseName==d.Base() && item.mPriority==d.Priority());
        Require(item.mValid==d.Valid() && item.mShared==d.Shared());
        Require(item.mStarts==d.Starts() && item.mCount==d.Instances());
        auto& rows=item.mConditions;
        Require(rows.size()==d.Count());
        for (U j=0;j<rows.size();++j) {
            Require(rows[j].size()==d.Width(j));
            for (U k=0;k<rows[j].size();++k) Require(rows[j][k]==d.Value(j,k));
        }
    }
};
} // namespace strategyitem