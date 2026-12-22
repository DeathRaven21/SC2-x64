#include "EconomyOverlayPass.h"
#include "MeshBlueprint.h"
#include "UIManager.h"
#include "gpg/Str.h"
#include <limits>

namespace Moho::draw::detail {
namespace {
struct Rates {
    float energy,mass;
    explicit Rates(const UserUnit& unit) {
        const auto& values=unit.mUnitVariable.mEconomy;
        energy=(values[0].mEnergy-values[2].mEnergy)*10;
        mass=(values[0].mMass-values[2].mMass)*10;
    }
    static std::string Format(float value,bool energy) {
        if (value>-10 && value<10)
            return gpg::STR_Printf(energy ? "%+4.1f ":"%+4.1f",double(value));
        auto n=value>=-0x1p31f && value<0x1p31f ? int(value):std::numeric_limits<int>::min();
        return gpg::STR_Printf(energy ? "%+4i ":"%+4i",n);
    }
    std::string Energy() const { return Format(energy,true); }
    std::string Mass() const { return Format(mass,false); }
};

void Floating(EconomyOverlay& overlay,IUIManager& manager,UserUnit& unit,float fraction) {
    auto& labels=overlay.labels;
    auto it=labels.Find(&unit);
    if (it!=labels.entries.end()) {
        auto& entry=it->second;
        entry.elapsed+=fraction*.1f;
        if (!(entry.elapsed>entry.duration)) return;
        entry.elapsed=0;
    }
    using S=EconomyOverlaySettings;
    Rates rate(unit);
    if (rate.mass>0) overlay.AddText(manager,rate.Mass(),unit,S::mass,0xff00ff00);
    if (rate.energy>0) overlay.AddText(manager,rate.Energy(),unit,S::energy,0xffffff00);
}
void Panel(IGlyphRenderer& batch,const std::shared_ptr<CD3DBatchTexture>& texture,
           float x0,float y0,float x1,float y1) {
    batch.SetTexture(texture);
    batch.DrawQuad({{x0,y0,0},~0u,{0,0}},{{x1,y0,0},~0u,{1,0}},
                   {{x1,y1,0},~0u,{1,1}},{{x0,y1,0},~0u,{0,1}});
}
void Fixed(IGlyphRenderer& batch,EconomyOverlayParams& p,const Camera& camera,
           UserUnit& unit,const UserFrameReceiver::Record& record,float fraction) {
    auto* mesh=record.data.mMesh;
    if (!mesh) return;
    const auto& v=camera.scaled;
    const auto& pos=unit.mPosition;
    const float span=(pos.x*v.x+pos.z*v.z)+pos.y*v.y+v.w;
    if (span>=mesh->mIconFadeInZoom) return;
    const Rates rate(unit);
    if (rate.mass==0 && rate.energy==0) return;
    const auto position=record.pose.Interpolate(record.data,fraction).position;
    const auto screen=camera.Project(position,{0,camera.size.y,camera.size.x,0});
    const auto energy=rate.Energy(),mass=rate.Mass();
    if (!p.font || !p.mid || !p.left || !p.right) return;
    auto& font=*p.font;
    const float mw=font.Width(mass.c_str()),ew=font.Width(energy.c_str());
    const float w=mw>ew ? mw:ew,h=float(p.mid->height);
    const float x=float(Floor(screen.x-w*.5f)),y=float(Floor(screen.y-h*.5f));
    Panel(batch,p.mid,x,y,x+w,y+h);
    Panel(batch,p.left,x-float(p.left->width),y,x,y+h);
    Panel(batch,p.right,x+w,y,x+w+float(p.right->width),y+h);

    auto draw=[&](const std::string& text,float value,float offset) {
        const double baseline=Floor(offset)+font.Metrics().height+y;
        font.Draw(text.c_str(),batch,{x+1,float(baseline+1)},0xff000000);
        font.Draw(text.c_str(),batch,{x,float(baseline)},value>=0 ? p.positiveColor:p.negativeColor);
    };
    draw(energy,rate.energy,p.energyTopOffset);
    draw(mass,rate.mass,p.massTopOffset);
}
} // namespace

void PrepareEconomy(EconomyOverlay& overlay,IUIManager& manager,BatchTextureCache& textures) {
    auto& p=overlay.params;
    if (!overlay.loaded) {
        p.Load(manager.State(),textures);
        overlay.loaded=true;
    }
    if (!p.font) p.font=overlay.Font(p.fontSize,p.fontName.c_str());
}

void DrawEconomyUnits(IGlyphRenderer& batch,EconomyOverlay& overlay,IUIManager& manager,
                      const Camera& camera,const EconomyRecords& records,
                      const EconomyUnits& visible,float fraction) {
    for (auto& link:visible) {
        auto* unit=link.Get();
        if (!unit) continue;
        if (EconomyOverlaySettings::floating) {
            Floating(overlay,manager,*unit,fraction);
        } else if (!unit->mDead) {
            auto it=records.find(unit->mId.value);
            if (it!=records.end() && it->second.object.get()==unit)
                Fixed(batch,overlay.params,camera,*unit,it->second,fraction);
        }
    }
}
} // namespace Moho::draw::detail
