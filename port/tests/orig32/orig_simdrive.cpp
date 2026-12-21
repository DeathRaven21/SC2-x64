#include "simdrive_original.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    simdrive::Setup();
    return simdrive::Run<simdrive::Driver>(argc,argv);
}
