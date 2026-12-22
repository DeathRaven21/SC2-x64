#include "view_owner.h"

namespace viewowner {
static int Test(int argc,char** argv) {
    Setup();
    {
        Probe probe;
        Run(probe,argc>1?std::atoi(argv[1]):1024);
    }
    Finish();
    return 0;
}
} // namespace viewowner

int main(int argc,char** argv) { return camregion::WithCamera(argc,argv,viewowner::Test); }
