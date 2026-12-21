#include "neural.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return neural::Cases<neural::Network>(argc,argv);
}
