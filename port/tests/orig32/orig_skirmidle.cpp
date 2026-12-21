#include "skirm_idle.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    return skirmidle::Cases<skirmidle::Original>(argc,argv);
}
