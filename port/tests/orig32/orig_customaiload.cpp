#include "custom_ai_load.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    customaidefs::Runtime runtime;
    return customaiload::Run<customaiload::OriginalLoad>(argc,argv);
}