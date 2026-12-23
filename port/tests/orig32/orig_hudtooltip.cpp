#include "hud_tooltip.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    script32::State vm;
    hudtooltip::Prepare(vm);
    int result=hudtooltip::Run<hudtooltip::Original>(argc,argv);
    hudtooltip::Check(!vm.Top());
    return result;
}
