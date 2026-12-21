#include "build_progress.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using entitycatch32::CheckHandler;
    CheckHandler(0x1451744,0x6c6611,0x6c6621,-24);
    CheckHandler(0x145b5bc,0x6c686e,0x6c687e,-24,5);
    CheckHandler(0x145b53c,0x6c6aae,0x6c6abe,-24);
    CheckHandler(0x14516d4,0x6c6cfe,0x6c6d0e);
    CheckHandler(0x1451664,0x6c6f64,0x6c6f2d);
    CheckHandler(0x14515f4,0x6c718e,0x6c719e);
    CheckHandler(0x1451584,0x6c73e4,0x6c73ac,-24);
    CheckHandler(0x1451514,0x6c7604,0x6c75cc);
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=buildprogress::Cases<buildprogress::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
