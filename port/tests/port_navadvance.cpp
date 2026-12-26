#include "../src/moho/SimPrecision.h"
#include "navadvance_driver.h"
int main(int argc,char** argv) {
    if (navadvance::Cases<navadvance::Native>(argc,argv)) return 1;
    Moho::SimPrecision precision;
    return navadvance::Cases<navadvance::Native>(argc,argv);
}
