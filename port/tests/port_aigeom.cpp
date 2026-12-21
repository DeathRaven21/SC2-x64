#include "aigeom_fixture.h"
#include "../src/moho/DrawBox.h"
#include "../src/moho/Economy.h"

namespace aigeom {
struct Native {
    static void Between(Vector3 a,Vector3 b) { Print(Moho::draw::Segment3f::Between(a,b)); }
    static long double GetTotal(Total* totals,unsigned index) {
        Moho::SEconTotals econ{};
        std::memcpy(econ.mTotals,totals,sizeof(econ.mTotals));
        return econ.Total(Moho::EEconResource(index));
    }
};
}
int main(int argc,char** argv) {
    return aigeom::Run<aigeom::Native>(argc>1 ? std::atoi(argv[1]) : 4096);
}
