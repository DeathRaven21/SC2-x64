#include "HudStatus.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cmath>

namespace Moho::ui {
void HudStatus::Update(int tick,float fraction,const SEconTotals* economy,
                       float used,float cap,unsigned fullColor,bool refresh) {
    double time=(double(tick)+fraction)*double(.1f);
    float hours=float(std::floor(time/3600.));
    float minutes=float(std::floor((time-hours*3600.f)/60.));
    float seconds=float(std::floor(time-(minutes*60.f+hours*3600.f)));
    clock=gpg::STR_Printf("%02.0f:%02.0f:%02.0f",hours,minutes,seconds);
    if (!economy) return;
    const auto& stored=economy->mValues[0];
    if (refresh) {
        auto value=[](float amount) { return gpg::STR_Printf("%d",int(std::min(99999.f,amount))); };
        auto rate=[](float income,unsigned& color,unsigned positive) {
            color=income>0 ? positive : 0xffff0000;
            return income>0 ? gpg::STR_Printf("(+%0.0f)",double(income)*10.) : std::string("(0)");
        };
        energy=value(stored.mEnergy);
        mass=value(stored.mMass);
        auto& income=economy->mValues[1];
        energyRate=rate(income.mEnergy,energyColor,0xffffe587);
        massRate=rate(income.mMass,massColor,0xffb5ffa9);
        unitColor=used>=cap?fullColor:~0u;
        units=gpg::STR_Printf("%0.0f/%0.0f",used,cap);
    }
    float whole=std::floor(stored.mResearch);
    research=gpg::STR_Printf("%0.0f",std::min(whole,99.f));
    progress=std::clamp(stored.mResearch-whole,0.f,1.f);
}
} // namespace Moho::ui
