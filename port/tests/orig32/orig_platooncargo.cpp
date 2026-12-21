#include "platoon_cargo_host.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    int result=pcargo::Cases<pcargo::Original>(argc>1?std::atoi(argv[1]):456);
    porder::Finish();
    return result;
}
