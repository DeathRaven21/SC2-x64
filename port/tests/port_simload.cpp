#include "simload_native.h"

int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    return simload::Run<simload::World>(argc,argv);
}
