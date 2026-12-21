#include "skirm_demand.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return demand::Cases<demand::Original>(argc,argv);
}
