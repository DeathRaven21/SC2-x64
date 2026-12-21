#include "udp_native.h"
#include "udppeer_script.inc"

int main(int argc,char** argv) {
    udp::Run(argc>1?std::atoi(argv[1]):256);
}
