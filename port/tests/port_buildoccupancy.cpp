#include "build_occupancy.h"

int main(int argc,char** argv) {
    return occupancy::Run<occupancy::Spatial>(argc>1 ? std::atoi(argv[1]) : 2048);
}
