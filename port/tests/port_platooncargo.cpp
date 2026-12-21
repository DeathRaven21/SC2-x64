#include "platoon_cargo_host.h"
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    pcargo::Trace trace;
    return pcargo::Cases<pcargo::Native>(argc>1?std::atoi(argv[1]):456);
}
