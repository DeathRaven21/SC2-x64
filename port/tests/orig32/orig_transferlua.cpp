#include "transfer_lua.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    transferlua::Register();
    int rc=transferlua::Cases<transferlua::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
