#include "DebugWeapons.h"
#include "DebugDraw.h"
#include "EntityDB.h"
#include "RotationMath.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include "gpg/Str.h"
#include <utility>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
using Color=draw::DebugDraw::Color;

void Range(draw::DebugDraw& out,Vec center,float radius,Color color,unsigned slot,
           const std::string& name,bool minimum) {
    out.Circle(center,{0,1,0},radius,color,minimum ? 16 : 32);
    // Text is spaced in 22.5 degree increments around the same horizontal ring.
    long double angle=static_cast<long double>(slot)*0.39269909262657166f;
    Vec offset{float(draw::Cosine(angle)*radius),float(draw::Sine(angle)*radius),0};
    auto position=center+draw::RotationX(-1.5707963705062866f).Rotate(offset);
    auto text=gpg::STR_Printf(minimum ? "%s MinR(%.1f)" : "%s MaxR(%.1f)",name.c_str(),double(radius));
    out.labels.push_back({position,std::move(text),12,color});
}

void Heading(draw::DebugDraw& out,const Unit& unit,float arcCenter,float arcRange) {
    constexpr float radians=0.01745329238474369f;
    auto q=unit.GetTransform().rotation;
    float y=(q.w*q.y+q.z*q.x)*2;
    float x=1-(q.y*q.y+q.x*q.x)*2;
    float center=float(draw::Atan2(y,x)+arcCenter*radians);
    float spread=arcRange*radians;
    auto ray=[&](long double angle,Color color) {
        auto p=unit.GetPosition();
        Vec end{p.x+float(draw::Sine(angle)),p.y,p.z+float(draw::Cosine(angle))};
        out.Line(p,end,color);
    };
    ray(center,0xaf00ff00);
    ray(static_cast<long double>(center)-spread,0x0afff000);                  // literal at 0x7354ac
    ray(static_cast<long double>(center)+spread,0xaf0000ff);
}
} // namespace

void RDebugWeapons::Draw(Sim& sim) {
    auto& out=sim.PendingDraw();
    if (!sim.mEntities) return;
    for (auto [id,entity]:sim.mEntities->Units()) {
        auto* unit=entity->AsUnit();
        if (!unit || !unit->mArmy) continue;
        auto color=unit->mArmy->mVariable.mPlayerColor&0xafffffffu;
        unsigned count=unit->WeaponCount();
        for (unsigned i=0;i<count;++i) {
            auto* weapon=unit->WeaponAt(i);
            if (!weapon || !weapon->mEnabled) continue;
            // The label comes from the resolved unit slot. The live weapon
            // carries its own attributes and the blueprint for its firing arc.
            auto* body=unit->GetUnitBlueprint();
            auto* slot=body && i<body->mResolvedWeapons.size() ? body->mResolvedWeapons[i] : nullptr;
            // The original asks the attacker for the slot separately for
            // enabled state, live attributes, arc center and arc range.
            weapon=unit->WeaponAt(i);
            if (!weapon) continue;
            const auto& attr=weapon->mAttributes;
            auto center=unit->GetPosition()+attr.mOffset;
            if (slot) {
                if (attr.mMinRadius>0) Range(out,center,attr.mMinRadius,color,i,slot->mLabel,true);
                Range(out,center,attr.mMaxRadius,color,i,slot->mLabel,false);
            }
            auto* first=unit->WeaponAt(i);
            if (!first || !first->mBlueprint) continue;
            float arcCenter=first->mBlueprint->mHeadingArcCenter;
            auto* last=unit->WeaponAt(i);
            if (last && last->mBlueprint) Heading(out,*unit,arcCenter,last->mBlueprint->mHeadingArcRange);
        }
    }
}

void RegisterWeaponsOverlay() {
    RegisterDebugOverlay<RDebugWeapons>("RDebugWeapons",".?AVRDebugWeapons@Moho@@",
                                        "Weapons","Display weapon ranges");
}
} // namespace Moho
