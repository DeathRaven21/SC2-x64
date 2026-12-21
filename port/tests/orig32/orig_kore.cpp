#include "kore_vm.h"
#include "classic_locale.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    koretest::Prepare();
    return koretest::Run<koretest::Graph>(argc,argv,"kore32.tmp");
}
