#include "factorymove_native.h"

int main(int argc,char** argv) {
    factorymove::ReadCount(argc,argv);
    return unitspawn::Cases<factorymove::Run>(argc,argv);
}