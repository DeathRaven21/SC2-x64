#include "maui_frame.h"

namespace mauitest {
struct Original : FrameRoot {
    void LogTree() {
        dump=true;
        Call(0x999e70,{0,0,0,0,0,RootPtr()});
        Call(0x999ec0,{0,0,0,0,0,RootPtr()},{Bits(14),Bits(18)});
        dump=false;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mauitest::PrepareFrame();
    int result=mauitest::FrameCases<mauitest::Original>(argc,argv);
    mauitest::FinishFrame();
    return result;
}
