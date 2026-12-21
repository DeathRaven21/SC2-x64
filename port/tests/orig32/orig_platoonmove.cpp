#include "platoon_order_host.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    int result=porder::Cases<porder::Original>(argc>1?std::atoi(argv[1]):512);
    porder::Finish();
    return result;
}
