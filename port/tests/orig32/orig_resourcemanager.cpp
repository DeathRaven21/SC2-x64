#include "resource_manager.h"

namespace restest {

#include "../resource_script.inc"
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return restest::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
