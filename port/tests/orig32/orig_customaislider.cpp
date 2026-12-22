#include "custom_ai_widgets.h"

namespace customaiwidgets {
struct Original : OriginalScene {
    void Test(Case t) {
        U row=Build(t,0xc386d0);
        Check(scene[3]-scene[2]==28);
        U group=Field(Field(row+0x10)+0x40);
        Check(Find(group)==-2);
        Trace(group);
        constexpr U offsets[]{0x10,0x14,0x18,0x20,0x1c,0x24,0x28};
        for (U i=0;i<7;++i) {
            U item=Field(row+offsets[i]);
            Check(Find(item)==int(i));
            Trace(item);
        }
        Call(0xb211f0,{0,0,0,0,P(scene),group});
        Release(row,0xc38660);
    }
};
} // namespace customaiwidgets

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return customaiwidgets::Run<customaiwidgets::Original>(argc,argv);
}