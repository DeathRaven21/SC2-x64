#include "game_finder.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    gamefinder32::Prepare();
    return gamefinder::Run<gamefinder32::Original>(argc,argv);
}
