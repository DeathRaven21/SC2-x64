#include "custom_ai_widgets.h"

namespace customaiwidgets {
struct Original : OriginalScene {
    void Test(Case t) {
        U row=Build(t,0xc39cc0);
        Check(scene[3]-scene[2]==24);
        constexpr U offsets[]{0xc,0x10,0x14,0x1c,0x20,0x24};
        for (U i=0;i<6;++i) {
            U item=Field(row+offsets[i]);
            Check(Find(item)==int(i));
            Trace(item);
        }
        Release(row,0xc39c60);
    }
};
} // namespace customaiwidgets

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return customaiwidgets::Run<customaiwidgets::Original>(argc,argv);
}