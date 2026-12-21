#include "simload_original.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    cmdbuild32::Register();
    for (unsigned f:{0xb5ec70,0x10662a0,0x10662b0,0x107ccb0,0x107d410,0xb661b0,0x1066630,0x10671e0,
                     0x1098040,0x1098090,0x1098220}) Call(f);
    Call(0x1074bb0); // initialize the distance limit for pickup and drop searches
    simdrive::Setup(true);
    int result=simload::Run<simload::World>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40}) Call(f);
    cmdbuild32::Finish();return result;
}
