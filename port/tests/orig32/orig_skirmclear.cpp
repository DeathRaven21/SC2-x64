#include "skirm_expansion.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    bases32::Register();
    return expansion::Cases<expansion::Original>(argc,argv);
}
