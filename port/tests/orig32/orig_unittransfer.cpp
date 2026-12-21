#include "unit_transfer.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    int result=transfer::Cases<transfer::Driver>(argc,argv);
    scripttask32::Finish();
    return result;
}
