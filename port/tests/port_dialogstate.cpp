#include "uidialog_native.h"
#include "dialogstate_fixture.h"

namespace uidialog {
struct StateProbe:Native {
    using Native::Native;
    void Inspect() const {
        auto* scene=dialog.Current();
        Display(scene?int(scene-panels):-1,dialog.IsOpen(),dialog.Initialized(),
                dialog.Step(),Bits(dialog.Remaining()));
    }
    void Close() { dialog.Shutdown(); }
};
} // namespace uidialog
int main(int argc,char** argv) { return uidialog::StateCases<uidialog::StateProbe>(argc,argv); }
