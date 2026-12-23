#include "hudtooltip_native.h"

int main(int argc,char** argv) {
    Moho::ScriptState vm;
    hudtooltip::Prepare(vm);
    int result=hudtooltip::Run<hudtooltip::Native>(argc,argv);
    hudtooltip::Check(!lua_gettop(hudtooltip::L));
    return result;
}
