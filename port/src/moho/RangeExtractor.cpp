#include "RangeExtractor.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "MauiKeyCode.h"
#include "UnitBlueprint.h"
#include "UserCommandMode.h"
#include <algorithm>
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr auto infinity=std::numeric_limits<float>::infinity();                // 0x1088aa0, 0x108e540
const RUnitBlueprint* Blueprint(const UserUnit& u) {
    return dynamic_cast<const RUnitBlueprint*>(u.mBlueprint);
}

bool Ring(RangeRing& out,const gpg::Vector3& p,float lo,float hi) {
    out={p.x,p.z,lo,hi};
    return true;
}
bool Positive(RangeRing& out,const gpg::Vector3& p,float value) {
    return value>0 && Ring(out,p,0,value);
}
float ScanRadius(const RUnitBlueprint& bp) {
    float radius=bp.mAI.mStagingPlatformScanRadius;
    return radius>0 ? radius : bp.mAI.mGuardScanRadius;
}
float Radius(const RWeaponBlueprint& w) {
    return w.mEffectiveRadius>0 ? w.mEffectiveRadius : w.mMaxRadius;
}
bool Matches(WeaponRangeCategory kind,const RWeaponBlueprint& w) {
    return kind==UWRC_Maximum || w.mRangeCategory==kind;
}
void FirstWeapon(const UserUnit& unit,WeaponRangeCategory kind,float& lo,float& hi) {
    auto* bp=Blueprint(unit);
    if (!bp) return;
    const auto& weapons=unit.mUnitVariable.mWeapons;
    for (std::size_t i=0;i<bp->mResolvedWeapons.size() && i<weapons.size();++i) {
        auto* w=bp->mResolvedWeapons[i];
        if (!w || w->mDummyWeapon || !Matches(kind,*w) || !weapons[i].mUnknown12C) continue;
        if (hi<weapons[i].mUnknown124) hi=weapons[i].mUnknown124;
        if (!(weapons[i].mUnknown120>lo)) lo=weapons[i].mUnknown120;
        return;
    }
}
bool Disabled(const UserUnit& unit,unsigned flags) {
    auto& data=unit.mUnitVariable;
    return flags & unsigned(data.mAttributes.mToggleCaps) & unsigned(data.mUnknown1C);
}
unsigned Sensor(const UserUnit& unit,unsigned index) {
    return unit.mEntityAttributes.mWords[index]&0x7fffffffu;
}
bool CounterIntel(const UserUnit& u,float& radius) {                           // 0xab6510
    auto* bp=Blueprint(u);
    if (!bp || Disabled(u,RULEUTC_JammingToggle|RULEUTC_StealthToggle)) return false;
    auto& i=bp->mIntel;
    radius=float(std::max({i.mJamRadius.mMax,i.mSpoofRadius.mMax,Sensor(u,5),Sensor(u,6),Sensor(u,7)}));
    return radius>0;
}
} // namespace

gpg::Vector3 RangeSource::Position() const {
    return record.pose.Interpolate(record.data,fraction).position;
}

bool RangeSource::Weapon(WeaponRangeCategory kind,float& minimum,float& maximum) const {
    auto* bp=Blueprint(unit);
    if (!bp) return false;
    minimum=infinity;
    maximum=-infinity;                                                         // 0x108e520
    FirstWeapon(unit,kind,minimum,maximum);
    if (bp->mResolvedWeapons.empty() && unit.HasCategory(orders.rules,"FACTORY")) {
        for (auto& attachment:record.data.mAttachments) {
            auto it=orders.entities.find(attachment.mEntity.value);
            if (it==orders.entities.end()) continue;
            auto* child=dynamic_cast<UserUnit*>(it->second);
            if (child && !child->mDead && !child->mBeingBuilt)
                FirstWeapon(*child,kind,minimum,maximum);
        }
    }
    // The initial positive minimum participates even if no weapon was selected.
    return maximum>0 || minimum>0;
}

bool RangeSource::Intel(float& omni,float& radar,float& sonar) const {
    if (Disabled(unit,RULEUTC_IntelToggle)) return false;
    omni=float(Sensor(unit,4));
    radar=float(Sensor(unit,2));
    sonar=float(Sensor(unit,3));
    return omni>0 || radar>0 || sonar>0;
}

bool RangeSource::Shield(float& radius) const {
    auto* bp=Blueprint(unit);
    if (!bp) return false;
    radius=bp->mDefense.mShield.mShieldSize*.5f;
    return radius>0;
}

bool WeaponExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    for (auto* w:bp.mResolvedWeapons) {                                         // 0x9ee850
        if (!w || !Matches(category,*w) || w->mInitiallyDisabled) continue;
        float hi=Radius(*w);
        float lo=w->mMinRadius;
        return hi>0 && Ring(out,p,lo<infinity ? lo : 0,hi);
    }
    return false;
}
bool WeaponExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    float lo,hi;
    return source.Weapon(category,lo,hi) && Ring(out,source.Position(),lo,hi);   // 0x9ee7b0
}

bool CombinedMilitaryExtractor::Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const {
    return false;                                                              // 0x9ee750
}
bool CombinedMilitaryExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    if (source.unit.HasCategory(source.orders.rules,"OVERLAYMISC") &&
        MiscellaneousExtractor{}.Extract(out,source)) return true;
    return WeaponExtractor(UWRC_Maximum).Extract(out,source);                   // 0x9ee580
}

bool MiscellaneousExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    return Positive(out,p,ScanRadius(bp));                                      // 0x9ef630
}
bool MiscellaneousExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    auto* bp=Blueprint(source.unit);
    if (!bp) return false;
    float radius=ScanRadius(*bp);
    return radius>0 && Ring(out,source.Position(),0,radius);                    // 0x9ef570
}

bool ShieldExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    return Positive(out,p,bp.mDefense.mShield.mShieldSize*.5f);                 // 0x9eedc0
}
bool ShieldExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    // 0x9eed20 tests zero against the output, including unordered radii.
    float radius=0;
    source.Shield(radius);
    return !(0>=radius) && Ring(out,source.Position(),0,radius);
}

bool CountermeasureExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    if (ShieldExtractor{}.Extract(out,bp,p)) return true;                       // 0x9eea80
    float lo=infinity,hi=0;
    for (auto* w:bp.mResolvedWeapons) {
        if (!w || w->mRangeCategory!=UWRC_Countermeasure) continue;
        float radius=Radius(*w);
        if (hi<radius) hi=radius;
        if (!(w->mMinRadius>lo)) lo=w->mMinRadius;
    }
    return hi>0 && Ring(out,p,lo<infinity ? lo : 0,hi);
}
bool CountermeasureExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    float radius;
    if (source.Shield(radius)) return Ring(out,source.Position(),0,radius);      // 0x9ee980
    return WeaponExtractor(UWRC_Countermeasure).Extract(out,source);
}

bool IntelExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    auto& i=bp.mIntel;
    return Positive(out,p,float(std::max({i.mOmniRadius,i.mRadarRadius,i.mSonarRadius,
                                          i.mRadarStealthFieldRadius})));       // 0x9eef10
}
bool IntelExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    float omni=0,radar=0,sonar=0;
    if (!source.Intel(omni,radar,sonar)) return false;
    return Ring(out,source.Position(),0,std::max({omni,radar,sonar}));          // 0x9eee40
}

bool OmniExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    return Positive(out,p,float(bp.mIntel.mOmniRadius));                       // 0x9ef0d0
}
bool OmniExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    float omni=0,radar=0,sonar=0;
    source.Intel(omni,radar,sonar);
    return omni>0 && Ring(out,source.Position(),0,omni);                     // 0x9ef020
}

bool RadarExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    return Positive(out,p,float(bp.mIntel.mRadarRadius));                       // 0x9ef210
}
bool RadarExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    float omni=0,radar=0,sonar=0;
    source.Intel(omni,radar,sonar);
    return radar>0 && Ring(out,source.Position(),0,radar);                     // 0x9ef160
}

bool SonarExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    return Positive(out,p,float(bp.mIntel.mSonarRadius));                       // 0x9ef350
}
bool SonarExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    float omni=0,radar=0,sonar=0;
    source.Intel(omni,radar,sonar);
    return sonar>0 && Ring(out,source.Position(),0,sonar);                     // 0x9ef2a0
}

bool CounterIntelExtractor::Extract(RangeRing& out,const RUnitBlueprint& bp,const gpg::Vector3& p) const {
    // The blueprint preview reads the two boolean bytes as unit radii.
    auto& i=bp.mIntel;
    return Positive(out,p,float(std::max({i.mJamRadius.mMax,i.mSpoofRadius.mMax,i.mRadarStealthFieldRadius,
                                          unsigned(i.mSonarStealth),unsigned(i.mCloak)}))); // 0x9ef470
}
bool CounterIntelExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    float radius;
    return CounterIntel(source.unit,radius) && Ring(out,source.Position(),0,radius); // 0x9ef3e0
}

bool WaypointAbilityExtractor::Extract(RangeRing&,const RUnitBlueprint&,const gpg::Vector3&) const {
    return false;                                                              // 0x9ef9e0
}
bool WaypointAbilityExtractor::Extract(RangeRing& out,const RangeSource& source) const {
    auto mode=GetUserCommandMode(source.orders.view.lua);                       // 0x9ef6b0
    if (mode.name!="order") return false;
    auto field=LuaRawField(mode.data,"name");
    if (!field.Push()) return false;
    auto* state=field.State();
    auto* name=lua_tostring(state,-1);
    auto cap=RULEUCC_Invalid;
    auto ref=gpg::REF_Make(&cap);
    if (name) ref.mType->SetLexical(ref,name);
    lua_pop(state,1);
    if (cap!=RULEUCC_Jump && cap!=RULEUCC_Teleport) return false;
    auto& unit=source.unit;
    auto* command=unit.mQueue ? unit.mQueue->Last() : nullptr;
    auto p=command && source.keys && source.keys->IsKeyDown(MKEY_SHIFT) ?
           command->Target(source.orders.entities).Position() : source.Position();
    return Ring(out,p,0,unit.mUnitVariable.mAttributes.mValues[cap==RULEUCC_Jump ? 27 : 28]);
}
} // namespace Moho