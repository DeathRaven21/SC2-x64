#include "worldview_native.h"
#include "selectionbar_fixture.h"
#include "../src/moho/SelectionBar.h"
#include "../src/moho/SimVectorInsert.h"
#include "../src/moho/UnitBlueprint.h"
#include "selectionstorage_fixture.h"

namespace selectionstorage {
using namespace Moho;
using Group=ui::SelectionBar::Group;
static RUnitBlueprint* blueprints[Units];

struct Native {
    UserUnit units[Units];
    std::vector<Group> rows;
    static void Initialize() {}
    Native() {
        for (U i=0;i<Units;++i) units[i].mId={i};
    }
    void Reserve(U count) { rows.reserve(SimVectorCount<Stride>(count)); }
    U Size() const { return U(rows.size()); }
    U Capacity() const { return U(rows.capacity()); }
    void Push(U id,U mask) {
        Group row{blueprints[id],{}};
        for (U i=0;i<Units;++i)
            if (mask&(1u<<i)) row.units.try_emplace(&units[i],&units[i]);
        SimVectorInsert<Stride>(rows,rows.size(),row);
    }
    void Clone(U pos,U source) { SimVectorInsert<Stride>(rows,pos,rows[source]); }
    void Erase(U first,U last) {
        auto it=rows.erase(rows.begin()+first,rows.begin()+last);
        Check(it==rows.begin()+first);
    }
    void DumpRow(const Group& row) const {
        U id=0,mask=0;
        while (id<Units && blueprints[id]!=row.blueprint) ++id;
        Check(id<Units);
        for (const auto& [unit,weak]:row.units) {
            Check(unit==weak.Get());
            mask|=1u<<unit->mId.value;
        }
        Row(id,mask);
    }
    void Dump() const { for (const auto& row:rows) DumpRow(row); }
    void Copies(U) {
        std::vector<Group> copy(rows.begin(),rows.begin()+4);
        std::copy_backward(copy.begin(),copy.begin()+3,copy.end());
        std::copy(copy.begin()+1,copy.begin()+3,copy.begin());
        std::fill(copy.begin()+3,copy.end(),rows[5]);
        for (auto& row:copy) DumpRow(row);
        copy.clear();
        std::vector<Group> filled(4,rows[2]);
        for (auto& row:filled) DumpRow(row);
        Group saved=rows[6];
        DumpRow(saved);
        UserSelection members;
        members=rows[1].units;
        auto& source=members;
        members=source;
        Check(members.size()==rows[1].units.size());
    }
    static void Limits() {
        Check(SimVectorAppendCapacity<Stride>(0x1999998)==0x1999999);
        try { SimVectorAppendCapacity<Stride>(0x1999999);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace selectionstorage

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BarRecords().c_str());
    catalog.Publish();
    for (unsigned i=0;i<selectionstorage::Units;++i)
        selectionstorage::blueprints[i]=static_cast<Moho::RUnitBlueprint*>(catalog.rules->AtOrdinal(i));
    return selectionstorage::Run<selectionstorage::Native>(argc,argv);
}
