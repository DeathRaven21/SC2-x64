#include "unitspawn_native.h"

int main(int argc,char** argv) {
    if (argc>2 && !std::strcmp(argv[2],"--failures")) {
        unitspawn::Native engine;
        engine.CheckFailures();
        return 0;
    }
    return unitspawn::Cases<unitspawn::Native>(argc,argv);
}
