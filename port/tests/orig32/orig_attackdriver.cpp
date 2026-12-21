#include "attack_driver.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=attackdriver::Cases<attackdriver::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}