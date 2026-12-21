#include "projectile_sweep.h"
namespace projsweep {
struct Original : OriginalWorld {
    void Step(const Scene& s) {
        Configure(s);
        Call(0x78bf30,{},{p});
        Show();
    }
};
} // namespace projsweep
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    projsweep::Prepare();
    int rc=projsweep::Cases<projsweep::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
