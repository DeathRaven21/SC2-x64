#include "template_selection.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=templategen::Run<templategen::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
