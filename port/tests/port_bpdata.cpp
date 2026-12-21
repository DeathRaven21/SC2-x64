#include "../src/moho/ScriptState.h"
#include "bpdata_fixture.h"

int main(int argc,char** argv) {
    Moho::ScriptState vm;
    return bpdata::Run(vm.Get(),argc,argv);
}
