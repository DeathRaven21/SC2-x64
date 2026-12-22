#include "game_light_fx.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    gamelightfx::Environment environment;
    return gamelightfx::Run<gamelightfx::Original>(argc,argv);
}
