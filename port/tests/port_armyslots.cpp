#include "UserArmyVector.h"
#include "UserResearch.h"
#include "armyslots_fixture.h"
#include <cstring>

namespace armyslots {
using namespace Moho;
struct Native {
    UserArmy armies[4];
    void Fill(U count,U initial,bool defaultFill) {
        auto slots=defaultFill?UserArmySlots(count):UserArmySlots(count,initial?armies+initial-1:nullptr);
        Check(slots.size()==count);
        std::printf("%u/%u",U(slots.size()),U(slots.capacity()));
        for (auto* army:slots) std::putchar(army?'1'+int(army-armies):'0');
        std::putchar('\n');
    }
    void Limit() {
        Check(SimVectorCount<4>(0x3fffffffu)==0x3fffffffu);
        try { UserArmySlots(0x40000000u); Check(false); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace armyslots
int main(int argc,char** argv) { return armyslots::Run<armyslots::Native>(argc,argv); }
