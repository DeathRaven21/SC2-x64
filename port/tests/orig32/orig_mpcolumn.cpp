#include "frontend_scene.h"
#include "../mpcolumn_fixture.h"

namespace mpcolumn {
struct Label {
    U pad[0x7c/4]{};
    stats32::Text text{};
};
static void Play(Trial t) {
    std::array<Label,count> labels;
    U rows[count]{};
    for (U j=0;j<t.Rows();++j) {
        stats32::Init(labels[j].text,t.Value(j).c_str());
        rows[j]=P(&labels[j]);
    }
    Call(0xcb12e0,{},{P(rows),P(rows+t.Rows()),t.Budget(),0});
    for (U j=0;j<t.Rows();++j) {
        std::printf(" %u",U((rows[j]-P(labels.data()))/sizeof(Label)));
        stats32::Take(labels[j].text);
    }
}
} // namespace mpcolumn
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    stats32::PrepareValues();
    return mpcolumn::Run(argc,argv,mpcolumn::Play);
}
