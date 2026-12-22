#include "ui_dialog.h"
#include "../dialogstate_fixture.h"

namespace uidialog {
struct StateProbe:Original {
    explicit StateProbe(Case value):Original(value) {
        // Touch the fields written by the startup routine. The tutorial
        // selector and pause byte come from zero-initialized global storage.
        for (U offset:{0u,4u,8u,16u,20u,24u,28u,32u,36u}) Word(panel+offset)=~0u;
        Byte(panel+12)=Byte(panel+13)=1;
        Check(Call(0xc87af0)==panel);
        for (U offset:{0u,4u,8u,16u,20u,24u,28u,32u,36u}) Check(!Word(panel+offset));
    }
    void Inspect() const {
        U scene=Call(0xc87ad0);
        Display(scene?PanelId(scene):-1,Byte(panel+12),Byte(panel+13),Word(panel+16),Word(panel+20));
    }
    void Close() { Call(0xc87b40); }
};
} // namespace uidialog
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    uidialog::Redirect();
    return uidialog::StateCases<uidialog::StateProbe>(argc,argv);
}
