#pragma once
#include "neural_fixture.h"

namespace neuralrefs {
using namespace neural;
template<class Refs> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    floats::Random rng{0x66ac30};
    Refs::Register();
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Refs refs;
        auto row=Data(rng,i%14);
        refs.RowReference(row,i%6==0);
        refs.LayerReference(i%3,i%4==0,i%10==0);
        std::putchar('\n');
    }
    Refs::Finish();
    return 0;
}
} // namespace neuralrefs