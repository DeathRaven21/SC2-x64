#include "influence_archive.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return influencearchive::Cases<influencearchive::Original>(
        argc>1 ? std::atoi(argv[1]):256,"influencearchive32.tmp");
}
