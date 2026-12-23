#include "mpcolumn_fixture.h"
#include "../src/moho/MultiplayerSummary.h"

namespace mpcolumn {
static void Play(Trial t) {
    std::array<Moho::ui::Element,count> labels;
    std::vector<Moho::ui::Element*> rows;
    for (U j=0;j<t.Rows();++j) {
        labels[j].style.text=t.Value(j);
        rows.push_back(&labels[j]);
    }
    Moho::SortSummaryColumn(rows,int(t.Budget()));
    for (auto* item:rows) std::printf(" %u",U(item-labels.data()));
}
} // namespace mpcolumn
int main(int argc,char** argv) {
    return mpcolumn::Run(argc,argv,mpcolumn::Play);
}
