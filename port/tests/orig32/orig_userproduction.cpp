#include "user_play.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace freshproduction;
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(false);
    Call(0x106b7b0);Call(0x106b7d0);
    Call(0x1066630);
    Prepare();
    orders32::RegisterUserForms();
    Cases(argc,argv,[](const Plan& d) {
        Test(d,Submit);
        Verify(!taskcounts32::Count(0x4f5660) && watch32::Empty());
    });
    FinishSpawn();
    Call(0x10a3aa0);Call(0x10a3a90);
    Call(0x10be800);
    cmd32::ReleaseCommand();
}
