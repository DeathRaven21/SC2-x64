#include "skirmishvectors_fixture.h"
#include "../src/moho/SkirmishOptionVector.h"

namespace skirmishvectors {
using namespace Moho;
using Option=SkirmishMenu::Option;
struct Native {
    skirmish::Options rows;
    Option row;
    void Begin(U seed) {
        row.selected=int(seed);
        row.initial=int(seed*3);
        row.index=int(seed*7);
        row.label=Field(seed,0);
        row.help=Field(seed,1);
        row.key=Field(seed,2);
        row.pref=Field(seed,3);
        row.controllerOverride=Field(seed,4);
    }
    void Choice(U at,U seed) {
        SkirmishSetup::Choice source{Field(seed,5),Field(seed,6),Field(seed,7)};
        auto copy=source;
        auto pos=skirmish::InsertChoice(row.values,at,copy);
        Check(pos==row.values.begin()+at);
        copy={};
        Check(pos->key==source.key && pos->name==source.name && pos->help==source.help);
    }
    void CloneChoice(U at,U from) { skirmish::InsertChoice(row.values,at,row.values[from]); }
    static std::string Contents(const Option& item) {
        auto text=Row(item.selected,item.initial,item.index);
        for (auto* field:{&item.label,&item.help,&item.key,&item.pref,&item.controllerOverride})
            text+=":"+*field;
        for (const auto& choice:item.values)
            text+="|"+choice.key+":"+choice.name+":"+choice.help;
        return text;
    }
    void Add(U at) {
        std::printf(" %s",Extent(U(row.values.size()),U(row.values.capacity())).c_str());
        auto before=Contents(row);
        auto pos=skirmish::InsertOption(rows,at,row);
        Check(pos==rows.begin()+at && Contents(*pos)==before);
        {
            Option copy=row;
            Check(Contents(copy)==before && copy.values.size()==copy.values.capacity());
            if (!row.values.empty()) {
                Check(pos->values.data()!=row.values.data() && copy.values.data()!=row.values.data());
                copy.values.front().key="changed";
                Check(Contents(row)==before);
            }
        }
        row={};
        Check(Contents(*pos)==before);
    }
    U Size() const { return U(rows.size()); }
    void Clone(U at,U from) { skirmish::InsertOption(rows,at,rows[from]); }
    void Assign(U to,U from) { rows[to]=rows[from]; }
    void Erase(U first,U last) {
        auto next=skirmish::EraseOptions(rows,first,last);
        Check(next==rows.begin()+first);
    }
    void Trace() const {
        std::printf(" options%s",Extent(Size(),U(rows.capacity())).c_str());
        for (const auto& o:rows)
            std::printf("%s %s",Extent(U(o.values.size()),U(o.values.capacity())).c_str(),Contents(o).c_str());
    }
    template<U width> static void Limit() {
        constexpr U n=0xffffffffu/width;
        Check(SimVectorAppendCapacity<width>(n-1)==n);
        try {
            SimVectorAppendCapacity<width>(n);
            Check(false);
        } catch (const std::length_error& e) { std::puts(e.what()); }
    }
    static void Limits() { Limit<0x54>();Limit<0xa8>(); }
};
} // namespace skirmishvectors

int main(int argc,char** argv) {
    return skirmishvectors::Run<skirmishvectors::Native>(argc,argv);
}
