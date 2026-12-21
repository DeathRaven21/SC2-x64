#include "kore_runtime.h"
#include "../korethread_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    RegisterArchive();
    return korelua::Run(argc>1 ? unsigned(std::atoi(argv[1])) : 2048);
}
