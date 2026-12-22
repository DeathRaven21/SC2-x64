#include "custom_ai_save.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    customaidefs::Runtime runtime;
    return customaisave::Run<customaisave::Original>(argc,argv);
}