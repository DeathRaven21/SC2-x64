#include "net_udp.h"
#include "../udppeer_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    udp::Prepare();
    udp::Run(argc>1?std::atoi(argv[1]):256);
}
