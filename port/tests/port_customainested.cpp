#include "customainested_fixture.h"
#include "../src/moho/CustomAIOption.h"
#include <iterator>

namespace customainested {
using namespace Moho;
using namespace Moho::UICustomAI;
struct Native {
    U index;
    AIOption<OptionRanges> ranges;
    AIOption<OptionSelection> selections;
    explicit Native(U i) : index(i) {}
    void Seed(U n) {
        for (U j=1;j<=n;++j) {
            const auto level=ECustomAIDiff(j);
            if (index%2) {
                auto& item=selections.defaults[level];
                item.AddName(Item(j));
                item.Select(Item(j));
                item.SetDefault(level,int(Bits(j)));
            } else {
                auto& item=ranges.defaults[level];
                item.minimum=floats::FromBits(Bits(j));
                item.SetDefault(level,item.minimum);
            }
        }
    }
    static void Print(const AIOption<OptionRanges>& data) {
        for (const auto& e:data.defaults)
            Value(e.first,floats::Bits(e.second.minimum),floats::Bits(e.second.Default(e.first)));
    }
    void Trace() const {
        if (!(index%2)) { Print(ranges);return; }
        for (const auto& e:selections.defaults) {
            Value(e.first,U(e.second.SelectedIndex()),U(e.second.Default(e.first)));
            Text(e.second.Selected());
        }
    }
    void Copy() const {
        auto copy=ranges;
        Print(copy);
    }
    template<class Map> static void Drop(Map& map,U a,U b) {
        auto it=map.erase(std::next(map.begin(),a),std::next(map.begin(),b));
        Word(it==map.end()?~0u:U(it->first));
    }
    void Erase(U a,U b) {
        if (index%2) Drop(selections.defaults,a,b);
        else Drop(ranges.defaults,a,b);
    }
};
} // namespace customainested

int main(int argc,char** argv) { return customainested::Run<customainested::Native>(argc,argv); }