#include "poseplay_native.h"
int main(int argc,char** argv) {
    return animtest::Run<poseplay::Native,poseplay::Timeline<poseplay::Native>>(argc,argv);
}
