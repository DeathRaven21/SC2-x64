#include "motion_terrain_native.h"

int main(int argc,char** argv) {
    return motionterrain::Run<motionterrain::Native>(argc>1 ? std::atoi(argv[1]):4096);
}
