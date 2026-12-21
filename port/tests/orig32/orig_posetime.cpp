#include "poseplay.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return animtest::Run<poseplay::Original,poseplay::Timeline<poseplay::Original>>(argc,argv);
}
