#include <float.h>
#include "navadvance_driver.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    if (navadvance::Cases<navadvance::Original>(argc,argv)) return 1;
    _controlfp(_PC_24,_MCW_PC);
    return navadvance::Cases<navadvance::Original>(argc,argv);
}
