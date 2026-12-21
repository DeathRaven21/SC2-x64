#include "cmdteleport_original.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    cmdteleport::TestCatch(0x6fa514,0x6fa4dc);
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220,0x1074bb0,0x1072be0}) Call(f);
    bvser32::Word(0x18f95e8)=1;
    int result=cmdteleport::Run<cmdteleport::Original>(argc,argv);
    scripttask32::Finish();return result;
}
