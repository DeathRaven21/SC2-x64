#include "ai_placement.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x106d0c0);
    aibrain32::Describe();
    return aiplacement::Run<aiplacement::Original>(argc>1 ? std::atoi(argv[1]):512);
}
