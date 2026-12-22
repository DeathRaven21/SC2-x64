#include "worldview_native.h"
#include "../src/moho/MauiKeyCode.h"
#include "../src/moho/RangeExtractor.h"
#include "rangeextract_fixture.h"

namespace worldselect {
struct RangeHost : Native {
    using Native::Native;
    void Extract(const Ranges& r) {
        auto& unit=units[0];
        auto& bp=*static_cast<RUnitBlueprint*>(unit.mBlueprint);
        bp.mAI.mGuardScanRadius=r.guard;
        bp.mAI.mStagingPlatformScanRadius=r.staging;
        bp.mDefense.mShield.mShieldSize=r.shield;
        auto& intel=bp.mIntel;
        intel.mOmniRadius=r.Sensor(0);
        intel.mRadarRadius=r.Sensor(1);
        intel.mSonarRadius=r.Sensor(2);
        intel.mRadarStealthFieldRadius=r.Sensor(3);
        intel.mCloak=r.cloak;
        intel.mSonarStealth=r.stealth;
        intel.mJamRadius.mMax=r.Sensor(4);
        intel.mSpoofRadius.mMax=r.Sensor(5);
        for (U i=0;i<8;++i) unit.mEntityAttributes.mWords[i]=r.Sensor(i+6);
        unit.mUnitVariable.mUnknown1C=int(r.flags);
        auto& attrs=unit.mUnitVariable.mAttributes;
        attrs.mToggleCaps=ERuleBPUnitToggleCaps(r.caps);
        attrs.mValues[27]=float(r.trial%13);
        attrs.mValues[28]=float(r.trial%19);
        UserFrameReceiver::Record record;
        record.data.mAttachments.resize(3,{});
        record.data.mAttachments[0].mEntity={13};
        record.data.mAttachments[1].mEntity={55};
        record.data.mAttachments[2].mEntity={14};
        units[2].mBeingBuilt=r.trial%7==0;
        record.data.mUnknown60=r.rate;
        std::memcpy(&record.data.mTransform44.position,r.p,12);
        std::memcpy(&record.data.mTransform28.position,r.next,12);

        std::vector<std::unique_ptr<RWeaponBlueprint>> weapons;
        for (U a=0;a<3;++a) {
            auto& data=units[a].mUnitVariable;
            data.mWeapons.resize(r.Count(a));
            auto& list=static_cast<RUnitBlueprint*>(units[a].mBlueprint)->mResolvedWeapons;
            for (U i=0;i<r.Count(a);++i) {
                auto w=r.Level(a,i);
                auto& item=*weapons.emplace_back(std::make_unique<RWeaponBlueprint>("range",orders.rules));
                item.mRangeCategory=WeaponRangeCategory(w.kind);
                item.mDummyWeapon=w.dummy;
                item.mInitiallyDisabled=w.disabled;
                item.mEffectiveRadius=w.effective;
                item.mMaxRadius=w.maximum;
                item.mMinRadius=w.minimum;
                list.push_back(&item);
                data.mWeapons[i].mUnknown120=w.lo;
                data.mWeapons[i].mUnknown124=w.hi;
                data.mWeapons[i].mUnknown12C=w.active;
            }
        }

        ScriptState ui;
        view.lua=ui.Get();
        Verify(!ui.Run(CommandMode(r.trial).c_str(),"@range"));
        MauiKeyInput keys;
        keys.foreground=42;
        keys.windows.push_back({42,43});
        keys.keyState=[&](int) { return std::int16_t(r.shifted?-1:0); };
        RangeSource source{unit,record,orders,r.fraction,&keys};
        gpg::Vector3 p{r.p[0],r.p[1],r.p[2]};
        auto run=[&](const RangeExtractor& x) {
            RangeRing v{1,2,3,4};
            auto report=[&](bool found) {
                Show(found); Show(WordOf(v.x)); Show(WordOf(v.z)); Show(WordOf(v.minRadius)); Show(WordOf(v.maxRadius));
            };
            report(x.Extract(v,bp,p));
            report(x.Extract(v,source));
        };
        run(CombinedMilitaryExtractor{});
        for (U i=1;i<=6;++i) run(WeaponExtractor(WeaponRangeCategory(i)));
        run(CountermeasureExtractor{}); run(ShieldExtractor{}); run(IntelExtractor{});
        run(OmniExtractor{}); run(RadarExtractor{}); run(SonarExtractor{});
        run(CounterIntelExtractor{}); run(MiscellaneousExtractor{}); run(WaypointAbilityExtractor{});
        Verify(lua_gettop(view.lua)==0);
        for (auto& a:units) static_cast<RUnitBlueprint*>(a.mBlueprint)->mResolvedWeapons.clear();
        view.lua=nullptr;
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    auto data=worldselect::RangeCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::ExtractAll<worldselect::RangeHost>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}