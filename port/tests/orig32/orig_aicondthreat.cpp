#include "aicondthreat_host.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    for (auto f:{0x1067a50,0x1067c90,0xb661b0}) Call(f);
    return aicondthreat::Cases<aicondthreat::Original>(argc,argv);
}
