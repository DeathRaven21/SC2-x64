#include "creation_world.h"
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return sitetest::Cases<sitetest::Native>(argc>1 ? std::atoi(argv[1]):512);
}
