#include "worldview_native.h"
#include "rangelayers_fixture.h"
#include "../src/moho/RangeLayers.h"
#include "../src/moho/SceneRender.h"
#include "gpg/RenderTargets.h"

namespace worldselect {
struct Target final : gpg::gal::RenderTarget {
    Target(U w,U h) : RenderTarget({w,h,0}) {}
    void Bind(U) override { std::abort(); }
    void* GetDC() const override { std::abort(); }
};
struct LayerHost final : RangeLayers {
    Native::Manager manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    RangeRenderer range;
    const Layers* sample=nullptr;
    LayerHost(Data&,RRuleGameRules* rules) { orders.rules=rules; }
    void Draw(const gpg::Vector4& c,const RangeRings& rings,bool cutout) override {
        Verify(range.targets[0] && range.targets[1]);
        Show(range.pass);
        LayerWords(&c,4);
        Show(cutout);
        Show(rings.values.size());
        LayerWords(rings.values.data(),4*rings.values.size());
        if (!rings.values.empty()) ++range.pass;
    }
    void Offset(float x,float y) override { Show(WordOf(x)); Show(WordOf(y)); }
    U Width(U h) override { return sample->Width(h); }
    U Height(U h) override { return sample->Height(h); }
    void RenderLayers(const Layers& s) {
        sample=&s;
        ScriptState ui;
        view.lua=ui.Get();
        Verify(!ui.Run(s.Script().c_str(),"@layers"));
        using Settings=draw::SceneRenderSettings;
        Settings::renderSelectedRanges=s.selected;
        Settings::renderHighlightedRanges=s.highlighted;
        Settings::renderBuildRanges=s.build;
        Settings::intelFeather=s.feather;
        range.SetActive(s.Setup([&](const std::string& name,U mask,U a,U b,U c,bool cutout) {
            EntityCategory category;
            for (U j=0;j<3;++j) if ((mask>>j)&1u) category.mSet.Add(j);
            range.Define(name,category,a,b,c,{},{},cutout);
        }));
        UserFrameReceiver frames(orders,128,128);
        SimFrame f;
        f.mFocusArmy=s.focus;
        f.mNewArmies.resize(2);
        f.mResearchDefinitions.resize(2);
        f.mUpdates.mArmies.resize(2);
        for (U j=0;j<2;++j) {
            f.mNewArmies[j].mIndex=j;
            auto& army=f.mUpdates.mArmies[j];
            army.mPoint164={2.5f,3.5f};
            army.mPoint174={float(j),-2.f};
            army.mUnknown16C=int(s.i%4)-1;
            army.mUnknown170=s.radius;
            auto* bp=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(j));
            bp->mIntel.mRadarRadius=s.Sensor(j,0);
            bp->mIntel.mOmniRadius=s.Sensor(j,1);
            bp->mIntel.mSonarRadius=s.Sensor(j,2);
            bp->mDefense.mShield.mShieldSize=float(s.Sensor(j,3));
            auto& unit=f.mNewUnits.emplace_back().mEntity;
            unit.mEntity={12+j+(j<<20)};
            unit.mBlueprint=bp;
            auto& e=f.mUpdates.mEntities.emplace_back();
            e.mId=unit.mEntity;
            auto& d=e.mData;
            d.mUnknown114=s.Built(j);
            d.mUnknown115=s.Dead(j);
            d.mTransform28.position={51.f+j,8,6};
            d.mTransform44.position={12.f+j,8,4};
            d.mUnknown60=1;
            for (U k=0;k<8;++k) d.mAttributes.mWords[k]=s.Sensor(j,k+5);
        }
        frames.Apply(f);
        WorldCursor cursor;
        cursor.valid=s.valid;
        std::memcpy(&cursor.position,s.position,12);
        for (U j=0;j<2;++j) {
            auto* unit=frames.FindUnit({12+j+(j<<20)});
            Verify(unit!=nullptr);
            if (s.Chosen(j)) view.selected.try_emplace(j,unit);
            if (s.Target()==j) cursor.target.Set(unit);
        }
        RangeView v{frames,orders,cursor,s.fraction,nullptr,s.area,s.radius,{}};
        std::memcpy(&v.areaColor,s.color,16);
        auto first=std::make_shared<worldselect::Target>(s.width,s.height);
        auto second=std::make_shared<worldselect::Target>(s.height,s.width);
        range.pass=97;
        Render(range,v,s.head,s.zoom,first,second);
        Verify(!range.targets[0] && !range.targets[1] && first.use_count()==1 && second.use_count()==1);
        Show(range.pass);
        Verify(lua_gettop(view.lua)==0);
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
    worldselect::RunLayers<worldselect::LayerHost>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}