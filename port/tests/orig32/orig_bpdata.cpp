#include "script_state.h"
#include "../bpdata_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    script32::State vm;
    return bpdata::Run(vm.Get(),argc,argv);
}
