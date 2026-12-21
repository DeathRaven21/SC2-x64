#include "navgrid_driver.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navformation::RunGrid<navformation::GridOriginal>(argc,argv);
}
