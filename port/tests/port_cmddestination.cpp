#include "command_map.h"

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return destination::Run<destination::Native>(argc>1 ? std::atoi(argv[1]):4096);
}
