#include "command_map.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    buildcheck::Prepare();
    Call(0x1074bb0);Call(0x1097ec0);Call(0x1072be0);
    bvser32::Word(0x18f95e8)=1;
    return destination::Run<destination::Original>(argc>1 ? std::atoi(argv[1]):4096);
}
