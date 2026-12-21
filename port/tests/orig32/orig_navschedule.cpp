#include "navschedule_driver.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navwave::Setup();
    HookJump(0xf21edc,reinterpret_cast<void*>(navschedule::Format));
    return navschedule::Run<navschedule::OriginalManager>(argc,argv);
}
