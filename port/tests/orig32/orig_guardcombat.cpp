#include "guard_combat.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();spatial32::Prepare();
    int rc=orders::GuardCases<orders::Guard<false>>(argc,argv);
    weaponvm::Finish();
    return rc;
}
