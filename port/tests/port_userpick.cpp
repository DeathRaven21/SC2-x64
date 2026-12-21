#include "../src/moho/StrategicSettings.h"
#include "../src/moho/Camera.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/ScopedWeakPtr.h"
#include "scm_fixture.h"
#include "userpick_fixture.h"

namespace picktest {
using namespace Moho;

static std::shared_ptr<RScmResource> Mesh() {
    using namespace scmtest;
    Generate(3);
    auto* v=file.data()+Get(file.data()+16);
    auto n=Get(file.data()+24);
    for (U i=0;i<n;++i)
        std::memcpy(v+sizeof(ScmVertex)*i,i%2?&bounds.high:&bounds.low,12);
    auto mesh=RScmResource::Create("unit.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
    if (!mesh) std::abort();
    return mesh;
}

struct Rules final : RRuleGameRules {
    int next=0;
    std::map<std::string,EntityCategory> groups;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* name) const override {
        auto it=groups.find(name);
        if (it!=groups.end()) return it->second;
        return RRuleGameRules::LookupCategory(name);
    }
};

struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    Rules rules;
    std::unique_ptr<RUnitBlueprint> bp[4];
    std::unique_ptr<UserFrameReceiver> receiver;
    draw::Camera camera;
    gpg::Rect2i area{};
    float distance;

    explicit Native(const Case& c) : distance(c.distance) {
        Moho::StrategicSettings::zoomLowerBound=c.lowerBound;
        static auto mesh=Mesh();
        orders.rules=&rules;
        area={c.minimum,c.minimum,128,128};
        orders.playable=&area;
        receiver=std::make_unique<UserFrameReceiver>(orders,128,128);
        camera.SetViewport({0,0},{800,600});
        if (c.perspective) camera.SetFPS(800.f/600.f);
        else camera.SetOrthographic(80,60,1,256);
        camera.SetLookAt(c.perspective?Vector3{74,32,82}:Vector3{64,68,64},{64,8,64},
                         c.perspective?Vector3{0,1,0}:Vector3{0,0,-1});
        SimFrame frame;
        frame.mFocusArmy=0;
        frame.mNewArmies.resize(2);
        frame.mResearchDefinitions.resize(2);
        for (U i=0;i<4;++i) {
            const auto& t=c.items[i];
            auto& def=bp[i];
            def=std::make_unique<RUnitBlueprint>("u"+std::to_string(i),&rules);
            def->mDisplay.mUniformScale=t.scale;
            if (i==1 && c.match) def->mGeneral.mUpgradesFrom.mName="U0";
            for (U k=0;k<7;++k) if (t.mask&(1u<<k)) rules.groups[categories[k]].Add(*def);
            SSTIEntityConstantData info;
            info.mEntity={ids[i]};
            info.mBlueprint=def.get();
            if (i==2) frame.mNewEntities.push_back(info);
            else frame.mNewUnits.emplace_back().mEntity=info;
            auto& update=frame.mUpdates.mEntities.emplace_back();
            update.mId=info.mEntity;
            auto& d=update.mData;
            d.mTransform28=d.mTransform44={{t.w,0,t.y,0},t.p};
            d.mUnknown68={t.parent};
            d.mUnknown114=t.built;
            d.mUnknown115=t.dead;
            d.mUnknown0C={t.scale,t.scale,t.scale};
            if (t.visual) d.mScmResource=mesh;
        }
        receiver->Apply(frame);
        for (U i:{0u,1u,3u}) {
            auto* unit=receiver->FindUnit({ids[i]});
            unit->mFlags698=c.items[i].flag?32:0;
            unit->mUnitVariable.mFlags68[2]=c.items[i].busy;
        }
        if (c.upgrade) receiver->FindUnit({1})->mBuilder.Set(receiver->FindUnit({0}));
    }

    U Pick(Vector3 p,float dx,float radius) {
        auto screen=camera.Project(p);
        screen.x+=dx;
        auto* hit=receiver->Pick(camera,screen,distance,radius);
        return hit?hit->mId.value:~0u;
    }
};

// The old prop stays in the scene under fog while its ID is free for reuse.
// A visibility transition and receiver teardown must each release its links.
static void RetiredProps(bool reveal) {
    auto verify=[](bool condition) { if (!condition) std::abort(); };
    STIMap map{128,128};
    Case c{};
    c.items[2].p={64,4,64};
    c.items[2].w=.9238795f;
    c.items[2].y=.38268343f;
    Native session(c);
    auto& receiver=*session.receiver;
    auto& army=*receiver.Player().Army(0);
    auto grid=std::make_shared<CIntelGrid>(map,2);
    army.mConstant.mGrids[0]=grid;
    constexpr U id=ids[2];
    auto find=[&] { return receiver.Entries().at(id).object.get(); };
    ScopedWeakPtr<UserEntity> first(find());
    SimFrame killed;
    killed.mFocusArmy=0;killed.mFogOfWar=true;
    killed.mKilledProps.push_back({id});
    receiver.Apply(killed);
    verify(first.Get() && first.Get()->mHidden && !receiver.Entries().count(id));
    verify(!session.orders.entities.count(id));
    session.Pick(c.items[2].p,0,4);

    SimFrame reused;
    reused.mFocusArmy=0;reused.mFogOfWar=true;
    auto& info=reused.mNewEntities.emplace_back();
    info.mEntity={id};info.mBlueprint=session.bp[2].get();
    auto& update=reused.mUpdates.mEntities.emplace_back();
    update.mId=info.mEntity;
    update.mData.mTransform28=update.mData.mTransform44={{1,0,0,0},{48,4,48}};
    receiver.Apply(reused);
    ScopedWeakPtr<UserEntity> second(find());
    verify(first.Get() && first.Get()!=second.Get() && !second.Get()->mHidden);
    verify(receiver.Interpolate(*first.Get(),1).rotation.y!=0);
    session.Pick(c.items[2].p,0,4);
    if (reveal) {
        auto cell=IntelCellAt(c.items[2].p,grid->Step());
        grid->Cell(cell.x,cell.z)=1;
        SimFrame next;
        next.mFocusArmy=0;next.mFogOfWar=true;
        receiver.Apply(next);
        verify(!first.Get() && second.Get()==find());
        receiver.Apply(killed);
        verify(second.Get() && second.Get()->mHidden);
        next.mFogOfWar=false;
        receiver.Apply(next);
        verify(!second.Get());
    }
    session.receiver.reset();
    verify(!first.Get() && !second.Get());
}
} // namespace picktest

int main(int argc,char** argv) {
    picktest::RetiredProps(true);
    picktest::RetiredProps(false);
    return picktest::Run<picktest::Native>(argc,argv);
}
