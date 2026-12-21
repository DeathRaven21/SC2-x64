#include "kore_runtime.h"
#include "korelua_script.inc"
int main(int argc,char** argv) {
    return korelua::Run(argc>1 ? unsigned(std::atoi(argv[1])) : 512);
}
