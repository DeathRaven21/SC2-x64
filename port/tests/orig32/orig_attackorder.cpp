#include "attack_order.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=orders::Cases<orders::Live>(argc,argv);
    weaponvm::Finish();
    return rc;
}
