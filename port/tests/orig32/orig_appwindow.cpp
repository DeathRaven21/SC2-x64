#include "appwindow_mock.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return appwin::Run(argc>1?unsigned(std::atoi(argv[1])):2048);
}
