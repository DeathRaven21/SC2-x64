#include "ui_dialog.h"

namespace {
unsigned release;
int __cdecl Capture(unsigned entry) {
    release=entry;
    return 0;
}

struct WithShutdown : uidialog::Original {
    using Original::Original;
    void Shutdown() {
        using namespace uidialog;
        Call(release);
        Check(!Word(panel) && !Word(panel+4) && !Word(panel+8) && !Byte(panel+13));
    }
};
} // namespace

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    uidialog::Redirect();
    HookJump(0xefdfec,reinterpret_cast<void*>(Capture));
    Call(0x1093c60);
    uidialog::Check(release==0x10c0b70);
    return uidialog::Run<WithShutdown>(argc,argv);
}
