#pragma once
#include "sticommand_fixture.h"

namespace cameraentries {
using namespace sticmd;
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U seed=0;seed<n;++seed) {
        Driver d;
        for (U i=0;i<18+seed%23;++i) {
            U pos=i && (seed+i)%4 ? (seed+13*i+7)%i : i;
            U alias=i && (seed*3+i)%3 ? (seed*17+i+5)%i : i;
            d.Insert(pos,alias,Value(seed,i)%4);
            Check(d.Size()==i+1);
            Show(d.Capacity());
            for (U j=0;j<d.Size();++j) Show(d.Get(j));
        }
        std::puts("");
    }
    Driver::Limits();
    return 0;
}
} // namespace cameraentries