#include "../src/moho/HudStatus.h"
#include "hudstatus_fixture.h"

namespace hudstatus {
struct Player {
    Moho::ui::HudStatus status;
    void Update(const Frame& f) {
        Moho::SEconTotals totals;
        totals.mValues[0]={f.energy,f.mass,f.research};
        totals.mValues[1]={f.energyRate,f.massRate,0};
        status.Update(f.tick,f.fraction,f.observer?nullptr:&totals,f.used,f.cap,full,f.refresh);
    }
    const char* Text(int index) {
        const std::string* labels[]={&status.clock,&status.energy,&status.mass,&status.energyRate,
                                     &status.massRate,&status.units,&status.research};
        return labels[index]->c_str();
    }
    U Color(int index) {
        return index==3?status.energyColor:index==4?status.massColor:status.unitColor;
    }
    U Bar() { return Bits(status.progress); }
};
} // namespace hudstatus
int main(int argc,char** argv) {
    return hudstatus::Run<hudstatus::Player>(argc>1?std::atoi(argv[1]):4096);
}
