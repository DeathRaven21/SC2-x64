#include "creation_world.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x10677f0);
    return sitetest::Cases<sitetest::Original>(argc>1 ? std::atoi(argv[1]):512);
}
