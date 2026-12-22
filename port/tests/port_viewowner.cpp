#include "viewowner_native.h"

int main(int argc,char** argv) {
    viewowner::Probe probe;
    viewowner::Run(probe,argc>1?std::atoi(argv[1]):1024);
    probe.CheckOwnership();
}
