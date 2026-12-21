#include "projectile_sweep.h"
namespace projsweep {
struct Native : NativeWorld {
    void Step(const Scene& s) {
        Configure(s);
        CheckProjectileCollision(shot);
        Show();
    }
};
} // namespace projsweep
int main(int argc,char** argv) { return projsweep::Cases<projsweep::Native>(argc,argv); }
