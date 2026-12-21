#include "groundpass_original.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    groundpass::Install();
    int result=groundmesh::Run(argc,argv,groundpass::Test<groundpass::Original>);
    Call(0x1098fb0);
    return result;
}
