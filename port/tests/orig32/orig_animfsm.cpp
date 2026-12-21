#include "animfsm_world.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x1075b10);Call(0x1075b70);Call(0x1075bc0);Call(0x1075c10);Call(0x1075c40);
    return animfsm::Cases<animfsm::Original>(argc,argv);
}
