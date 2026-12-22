#include "appwindow_native.h"
int main(int argc,char** argv) {
    using namespace appwin;
    // Native-only failed write lock and null string must free without opening.
    failWriteLock=true;
    if (Write(L"failed") || owned || appwin::open || locked || Write(nullptr)) return 1;
    failWriteLock=false;
    return Run(argc>1?unsigned(std::atoi(argv[1])):2048);
}
