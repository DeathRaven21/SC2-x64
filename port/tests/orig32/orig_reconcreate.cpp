#include "recon_create.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    SetImport(0x10c5588,reinterpret_cast<void*>(reconcreate::ThreadId));
    Call(0x9d3d90);
    int rc=reconcreate::Run<reconcreate::Original>(argc>1?std::atoi(argv[1]):256);
    Call(0x9d3e00);
    weaponvm::Finish();
    return rc;
}
