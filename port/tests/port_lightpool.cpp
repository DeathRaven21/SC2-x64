#include "../src/moho/DynamicLightPool.h"
#include "lightpool_fixture.h"
int main(int argc,char** argv) {
    return lightpool::Run<Moho::DynamicLightPool>(argc>1?std::atoi(argv[1]):256);
}
