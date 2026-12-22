#include "model_sight.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return modelsight::Run<modelsight::Original>(argc,argv);
}
