#include "factorymove.h"

int main(int argc,char** argv) {
    factorymove::ReadCount(argc,argv);
    return RunSpawnFixture<factorymove::Run>(argc,argv);
}