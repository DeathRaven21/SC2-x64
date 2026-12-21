#include "attackslots_fixture.h"
#include "../src/moho/RotationMath.h"

namespace attackslots {
struct Native {
    using Slot=std::uintptr_t;
    double Angle(U value,U) {
        return Moho::draw::Atan2(floats::FromBits(value),1.f);
    }
    void Copy(Slot* slots,U from,U to,U count,Slot value) {
        auto first=slots+from,last=first+count,destination=slots+to,end=destination+count;
        std::memmove(destination,first,count*sizeof(Slot));
        Slot saved[16]{};
        Require(std::copy(destination,end,saved)==saved+count);
        std::fill(destination,end,value);
        Require(std::copy(saved,saved+count,first)==last);
        Require(std::copy(saved,saved+count,destination)==end);
        std::memmove(destination,first,count*sizeof(Slot));
        std::fill(first,last,value);
    }
};
} // namespace attackslots
int main(int argc,char** argv) { return attackslots::Run<attackslots::Native>(argc,argv); }