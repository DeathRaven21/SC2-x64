#include "spatialquery.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return tree::Queries<tree::OriginalQuery>(argc>1 ? std::atoi(argv[1]) : 4096);
}
