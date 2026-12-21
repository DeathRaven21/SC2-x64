#include "scr_break.h"
#include "../scrbreak_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    stats32::PrepareValues(true);
    return scr::Run(argc,argv);
}
