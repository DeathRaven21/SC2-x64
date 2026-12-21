#include "simbeat_original.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    simbeat::Redirect();
    return simbeat::Cases<simbeat::Original>(argc,argv);
}
