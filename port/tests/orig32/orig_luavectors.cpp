#include "lua_vector_vm.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return luavectors::Run<luavectors::Original>(argc>1 ? std::atoi(argv[1]) : 128);
}
