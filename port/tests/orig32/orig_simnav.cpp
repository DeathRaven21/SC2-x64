#include "simnav_original.h"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    simbeat::Redirect(true);navwave::Setup();
    HookJump(0xf21edc,reinterpret_cast<void*>(simnav::Format));
    return simnav::Run<simnav::Original>(argc,argv);
}
