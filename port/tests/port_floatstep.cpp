#include "floatstep_fixture.h"
#include "../src/gpg/FloatExp.h"

int main(int argc,char** argv) {
    unsigned short before,after;
    __asm__ volatile("fnstcw %0" : "=m"(before));
    int status=floatstep::Run(argc,argv,[](float v,bool) { return double(gpg::ExpX87(v)); });
    __asm__ volatile("fnstcw %0" : "=m"(after));
    if (before!=after) std::abort();
    return status;
}