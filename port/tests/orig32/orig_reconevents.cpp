#include "recon_events.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    reconevents::Prepare();
    int rc=reconevents::RunChanges<reconevents::Events>(argc>1?std::atoi(argv[1]):256);
    weaponvm::Finish();
    return rc;
}
