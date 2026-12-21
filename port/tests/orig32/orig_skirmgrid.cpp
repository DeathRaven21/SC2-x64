#include "skirm_grid.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x106d0c0);
    aibrain32::Describe();
    return skirmgrid::Cases<skirmgrid::Original>(argc,argv);
}
