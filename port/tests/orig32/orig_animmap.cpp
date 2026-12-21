#include "animmap_world.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return animmap::Cases<animmap::Original>(argc,argv);
}
