#include "ai_placement.h"

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aiplacement::Run<aiplacement::Native>(argc>1 ? std::atoi(argv[1]):512);
}
