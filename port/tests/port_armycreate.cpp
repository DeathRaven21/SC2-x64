#include "armycreate_native.h"

int main(int argc,char** argv) {
    using namespace armycreate;
    Register();
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):128;
    for (unsigned i=0;i<n;++i) {
        Sample d(i);
        World w(d);
        auto copy=w.rules.units;
        Show(copy.size());
        auto command=Launch(d.mask);
        auto army=CArmyImpl::Create(w.sim,d.index,command,w.setup,w.options,d.focus);
        w.sim.mArmies[d.index]=army.get();
        w.Trace(*army);
        army.reset();
        Require(!CAiBrain::InstanceCount() && !CPlatoon::InstanceCount());
    }
}
