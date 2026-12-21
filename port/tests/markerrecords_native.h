#pragma once
#include "markerrecords_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiMarkerRecords.h"
#include "../src/moho/ArchiveFields.h"

namespace markerrecords {
using namespace Moho;
using namespace gpg;
using List=AiMarkerUtility::List;
using Categories=std::map<int,List>;
struct Records {
    RType *marker,*list,*categories;
    const RIndexed* indexed;
    Records() {
        MARKER_RegisterRecords();
        MARKER_RegisterRecords();
        SER_RunHelpers();
        marker=bptest::Describe<AiMarker>();
        list=bptest::Describe<List>();
        categories=bptest::Describe<Categories>();
        indexed=list->IsIndexed();
        Check(indexed);
    }
    void Fill(Categories& m,Data d) {
        m.clear();
        for (U j=0;j<d.Count();++j) {
            auto& items=m[d.Key(j)];
            indexed->SetCount(&items,d.Size(j));
            for (U k=0;k<d.Size(j);++k) {
                auto entry=d.Value(j,k);
                items[k]={{entry.x,entry.y,entry.z},entry.name};
            }
        }
    }
    void Verify(Categories& m,Data d) {
        Check(m.size()==d.Count());
        bptest::Lexical(categories,&m);
        U j=0;
        for (auto& [key,items]:m) {
            Check(key==d.Key(j) && indexed->GetCount(&items)==int(d.Size(j)));
            bptest::Lexical(list,&items);
            for (U k=0;k<d.Size(j);++k) {
                auto ref=indexed->SubscriptIndex(&items,k);
                Check(ref.mObj==&items[k] && ref.mType==marker);
                auto point=items[k].mPosition;
                auto entry=d.Value(j,k);
                Check(items[k].mName==entry.name && point.x==entry.x && point.y==entry.y && point.z==entry.z);
            }
            ++j;
        }
    }
};
} // namespace markerrecords
