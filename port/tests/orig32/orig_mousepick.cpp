#include "maui_mouse.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return mousepick::Run<mousepick::Layers>(argc,argv);
}
