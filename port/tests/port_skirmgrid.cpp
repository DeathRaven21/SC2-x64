#include "skirm_grid_native.h"

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return skirmgrid::Cases<skirmgrid::Native>(argc,argv);
}
