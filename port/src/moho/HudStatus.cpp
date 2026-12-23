#include "HudStatus.h"
#include "UIScene.h"
#include "gpg/Str.h"
#include <cmath>
#include <cstdint>

namespace Moho::ui {
std::string HudStatus::Clock(int tick,float fraction) {
    double time=(double(tick)+fraction)*double(.1f);
    float hours=float(std::floor(time*(1./3600.)));
    float used=hours*3600.f;
    double minutes=std::floor((time-used)*(1./60.));
    double seconds=std::floor(time-(minutes*60.+used));
    return gpg::STR_Printf("%02.0f:%02.0f:%02.0f",hours,float(minutes),seconds);
}

void HudStatus::UpdateResources(const SEconTotals& economy,float used,float cap,unsigned fullColor) {
    auto& stored=economy.mValues[0];
    auto value=[](float amount) {
        // FISTP truncates to 64 bits. The format string reads the low word.
        int n=amount>99999.f?99999:amount>=-0x1p63f?int(std::int64_t(amount)):0;
        return gpg::STR_Printf("%d",n);
    };
    auto rate=[](float income,unsigned& color,unsigned positive) {
        color=income>0 ? positive : 0xffff0000;
        return income>0 ? gpg::STR_Printf("(+%0.0f)",double(income)*10.) : std::string("(0)");
    };
    energy=value(stored.mEnergy);
    mass=value(stored.mMass);
    auto& income=economy.mValues[1];
    energyRate=rate(income.mEnergy,energyColor,0xffffe587);
    massRate=rate(income.mMass,massColor,0xffb5ffa9);
    unitColor=used>=cap?fullColor:~0u;
    units=gpg::STR_Printf("%0.0f/%0.0f",used,cap);
}

void HudStatus::UpdateResearch(float points) {
    float whole=std::floor(points);
    research=gpg::STR_Printf("%0.0f",whole>99.f?99.f:whole);
    progress=points-whole;
    if (!(progress<1.f)) progress=1.f;
    if (progress<0.f) progress=0.f;
}

namespace {
// HUD values are already formatted. Keep authored colors unless the
// resource rate or the unit limit has an explicit color for this frame.
void Caption(Element* e,const std::string& text) {
    if (!e) return;
    e->style.text=text;
    e->style.localize=false;
}
void Tint(Element* e,const std::string& text,unsigned color) {
    Caption(e,text);
    if (e) e->style.color=color;
}
}

void HudStatus::PaintClock(Scene& scene) const {
    Caption(scene.Find("label_clock"),clock);
}

void HudStatus::PaintResources(Scene& scene,Element* unitCap) const {
    Caption(scene.Find("label_energy_val"),energy);
    Caption(scene.Find("label_mass_val"),mass);
    Tint(scene.Find("label_energy_rate"),energyRate,energyColor);
    Tint(scene.Find("label_mass_rate"),massRate,massColor);
    Tint(unitCap,units,unitColor);
}

void HudStatus::PaintResearch(Scene& scene) const {
    auto* label=scene.Find("label_research_val");
    auto* bar=scene.Find("sb_research_bar");
    if (label && bar) {
        Caption(label,research);
        bar->style.fill=progress;
    }
}

void HudStatus::Update(int tick,float fraction,const SEconTotals* economy,
                       float used,float cap,unsigned fullColor,bool refresh) {
    clock=Clock(tick,fraction);
    if (!economy) return;
    if (refresh) UpdateResources(*economy,used,cap,fullColor);
    UpdateResearch(economy->mValues[0].mResearch);
}
} // namespace Moho::ui
