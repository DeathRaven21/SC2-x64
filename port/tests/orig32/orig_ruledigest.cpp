#include "rules_digest.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return ruledigest::Run<ruledigest::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
