#include "skirm_demand.h"

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return demand::Cases<demand::Native>(argc,argv);
}
