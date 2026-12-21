#include "groundpass_native.h"

int main(int argc,char** argv) {
    return groundmesh::Run(argc,argv,groundpass::Test<groundpass::Native>);
}
