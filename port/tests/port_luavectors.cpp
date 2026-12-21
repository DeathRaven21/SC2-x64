#include "lua_vector_vm.h"

int main(int argc,char** argv) {
    return luavectors::Run<luavectors::Native>(argc>1 ? std::atoi(argv[1]) : 128);
}
