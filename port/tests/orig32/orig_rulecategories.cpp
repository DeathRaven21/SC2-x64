#include "rule_categories.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    return rulecategories::Run<rulecategories::Fixture>(argc>1 ? std::atoi(argv[1]) : 128);
}
