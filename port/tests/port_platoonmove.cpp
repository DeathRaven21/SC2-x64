#include "platoon_order_host.h"
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return porder::Cases<porder::Native>(argc>1?std::atoi(argv[1]):512);
}
