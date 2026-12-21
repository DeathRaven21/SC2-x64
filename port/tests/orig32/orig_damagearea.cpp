#include "damage_area.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=damagearea::Cases<damagearea::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
