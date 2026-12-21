#include "attack_path_host.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=attackPath::Cases<attackPath::Original>(argc,argv);
    porder::Finish();
    return result;
}
