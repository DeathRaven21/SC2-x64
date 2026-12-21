#include "materialize.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x1450948,0x7a6784,0x7a674d,-24);
    entitycatch32::CheckHandler(0x14508d8,0x7a698e,0x7a699e,-24);
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0x9670d0,reinterpret_cast<void*>(materialize::Done));
    HookJump(0x91de10,reinterpret_cast<void*>(materialize::Assign));
    HookJump(0x960bd0,reinterpret_cast<void*>(materialize::Initial));
    int result=materialize::Cases<materialize::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
