#include "userplay_native.h"

int main(int argc,char** argv) {
    using namespace freshproduction;
    bindtest::Entities host;
    DISK_SetFileSystem(std::make_unique<freshproduction::Files>());
    Register();
    RULES_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    UNITCOMMAND_RegisterEnums();
    STI_RegisterStates();
    UserUnit::RegisterReflection();
    gpg::SER_RunHelpers();
    Cases(argc,argv,[](const Plan& d) { Test(d,Submit); });
}
