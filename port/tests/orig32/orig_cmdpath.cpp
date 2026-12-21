#include "cmdpath.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    int rc=cmdpath::Run<cmdpath::Test32>(argc,argv);
    Call(0x10bf0d0);Call(0x10bf0f0);
    return rc;
}
