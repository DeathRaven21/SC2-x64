#include "friend_finder.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    friendfinder32::Prepare();
    return friendfinder::Run<friendfinder32::Original>(argc,argv);
}
