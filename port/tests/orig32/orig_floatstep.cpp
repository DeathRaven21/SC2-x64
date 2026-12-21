#include "orig32.h"
#include "../floatstep_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    unsigned short control;
    __asm__ volatile("fnstcw %0" : "=m"(control));
    if ((control&0x300)!=0x200) std::abort();
    return floatstep::Run(argc,argv,[](float v,bool second) {
        return CallF(second?0x66dce0:0x66dcb0,{},{floats::Bits(v)});
    });
}