#include "cache_fixture.h"
#include "../hacache_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return RunScript(argc > 1 ? atoi(argv[1]) : 50);
}
