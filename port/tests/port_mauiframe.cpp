#include "mauiframe_native.h"

namespace mauitest {
struct Native : FrameRoot {
    void LogTree() {
        dump=true;
        frame->DumpTree();
        frame->DumpAt(14,18);
        dump=false;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    mauitest::Sink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return mauitest::FrameCases<mauitest::Native>(argc,argv);
}
