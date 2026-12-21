#include "navwave_driver.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navwave::Setup();
    return navwave::Run<navwave::Original>(argc,argv);
}
