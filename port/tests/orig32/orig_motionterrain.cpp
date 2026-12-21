#include "motion_terrain_original.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    return motionterrain::Run<motionterrain::Original>(argc>1 ? std::atoi(argv[1]):4096);
}
