#include "worldview_native.h"
#include "constructioncatalog_fixture.h"
#include "constructstorage_fixture.h"
#include "../src/moho/ConstructionController.h"
#include "../src/moho/SimVectorInsert.h"
#include "gpg/Sort.h"

namespace production {
using namespace Moho;
using namespace Moho::ui;
using namespace Moho::ui::construction;
static RUnitBlueprint* records[8];

struct Native {
    std::vector<Group> rows;
    explicit Native(U n) {
        for (U i=0;i<8;++i) records[i]->mGeneral.mBuildIconSortPriority=Priority(n,i);
    }
    U Capacity() const { return U(rows.capacity()); }
    void Push(Row row) {
        SimVectorInsert<16>(rows,rows.size(),Group{records[row.id],int(row.count),int(row.cmd),bool(row.red)});
    }
    void Insert(U pos,U source) { SimVectorInsert<16>(rows,pos,rows[source]); }
    void Dump() const {
        for (U count:{0u,U(rows.size()/2),U(rows.size())}) {
            std::vector<Group> copy(rows.begin(),rows.begin()+count);
            for (auto& row:copy)
                Print(row.blueprint->mBlueprintOrdinal,U(row.count),U(row.last),row.red);
        }
    }
    void Sort(const U* ordinals,U count,U budget) {
        Choices values;
        for (U i=0;i<count;++i) values.push_back(records[ordinals[i]]);
        gpg::sort_detail::SortRange(values.begin(),values.end(),budget,Before);
        for (auto* bp:values) Print(bp->mBlueprintOrdinal);
    }
    void Builders(const U* ordinals,U first,U second) {
        UserUnit units[8];
        UserUnit* items[128];
        for (U i=0;i<8;++i) units[i].mId={i};
        for (U i=0;i<128;++i) items[i]=units+ordinals[i];
        using List=ConstructionController::BuilderList;
        List source;
        source.InsertRange(source.end(),items,items+first);
        List copy(source);
        auto dump=[&] {
            Print(U(copy.capacity()));
            for (auto* unit:copy) Print(unit->mId.value);
        };
        dump();
        source.EraseRange(source.begin(),source.end());
        source.InsertRange(source.end(),items,items+second);
        copy=source;
        auto* self=&copy;
        copy=*self;
        dump();
    }
    static void Limits() {
        Check(SimVectorAppendCapacity<16>(0xffffffe)==0xfffffff);
        try { SimVectorAppendCapacity<16>(0xfffffff);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace production

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::trayRecords);
    catalog.Publish();
    for (unsigned i=0;i<8;++i)
        production::records[i]=static_cast<Moho::RUnitBlueprint*>(catalog.rules->AtOrdinal(i));
    return production::Run<production::Native>(argc,argv);
}
