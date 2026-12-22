#include "scoreboard_scene.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return scoreboard::Run<scoreboard::Original,scoreboard::Actions>(argc,argv);
}
