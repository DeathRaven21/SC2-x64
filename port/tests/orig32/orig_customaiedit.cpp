#include "custom_ai_widgets.h"

namespace customaiwidgets {
struct Original : OriginalScene {
    void Test(Case t) {
        U row=Build(t,0xc3ac40);
        Check(scene[3]-scene[2]==16);
        for (U i=0;i<4;++i) {
            U item=Field(row+0xc+i*4);
            Check(Find(item)==int(i));
            Trace(item);
        }
        Release(row,0xc3ab80);
    }
};
} // namespace customaiwidgets

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return customaiwidgets::Run<customaiwidgets::Original>(argc,argv);
}