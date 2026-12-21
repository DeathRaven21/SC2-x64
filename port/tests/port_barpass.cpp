#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/LifeBarPass.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserFrame.h"
#include "barpass_fixture.h"
#include "bar_font_native.h"

namespace barpass {
using namespace Moho;

struct Target final : draw::LifeBarTarget, PrimitiveBatch {
    barlabels::FontTarget text;
    draw::LifeBarFont& Font() override { return text; }
    unsigned topology=0;
    std::vector<TextureVertex> vertices;
    std::vector<std::uint16_t> indices;
    PrimitiveBatch& Queue() override { return *this; }
    void Select(const char* name) override { std::printf("%s ",name); }
    void White() override { std::printf("w "); }
    void Submit() override {
        topology=Topology();
        vertices=Vertices();
        indices=Indices();
    }
    void PrintResult() {
        std::printf("f ");
        Print(mView);Print(mProjection);
        lifebars::Result(0,0,topology,vertices.data(),U(vertices.size()),
                         indices.data(),U(indices.size()));
    }
};

struct Native {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    struct Rules final : RRuleGameRules {
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext selection;
    UserOrderContext orders{driver,commands,selection};
    std::unique_ptr<RUnitBlueprint> blueprints[Count];
    std::unique_ptr<UserFrameReceiver> frame;
    std::vector<UserEntity*> visible;

    Native() {
        orders.rules=&rules;
        frame=std::make_unique<UserFrameReceiver>(orders,256,256);
    }
    void Check(const Sample& s) {
        SimFrame data;
        data.mFocusArmy=U(s.viewer);
        data.mTick=s.tick;
        if (visible.empty()) {
            data.mNewArmies.resize(3);
            data.mResearchDefinitions.resize(3);
            for (unsigned j=0;j<3;++j) data.mNewArmies[j].mIndex=j;
            for (unsigned j=0;j<Count;++j) {
                blueprints[j]=std::make_unique<RUnitBlueprint>("unit"+std::to_string(j),&rules);
                auto& c=data.mNewUnits.emplace_back().mEntity;
                c.mEntity={s.units[j].id};
                c.mBlueprint=blueprints[j].get();
            }
        }
        for (unsigned j=0;j<Count;++j) {
            const auto& u=s.units[j];
            auto& bp=*blueprints[j];
            bp.mLifeBarRender=u.render;
            bp.mDisplay.mHideLifebars=u.hidden;
            bp.mLifeBarSize=bp.mLifeBarHeight=0;
            auto& update=data.mUpdates.mEntities.emplace_back();
            update.mId={u.id};
            auto& d=update.mData;
            d.mTransform28={{1,0,0,0},u.position};
            d.mTransform44={{1,0,0,0},u.previous};
            d.mUnknown60=1;
            d.mUnknown115=u.dead;
            d.mUnknown1C[0]=u.health;
            d.mUnknown1C[1]=100;
            auto& state=data.mUpdates.mUnits.emplace_back();
            state.mId={u.id};
            state.mData.mUnknown20=u.state ? 1ll<<u.state : 0;
            state.mData.mFlags68[2]=u.attached;
            state.mUnknown458=u.flags;
            if (j%3==1) state.mData.mUnknown78[0]="Hero";
            if (j%4==0) state.mData.mUnknown78[1]="Unit";
        }
        frame->Apply(data);
        if (visible.empty()) {
            for (unsigned j=0;j<3;++j) for (unsigned k=0;k<3;++k)
                if (s.ally[j]&(1u<<k)) frame->Player().Army(j)->mVariable.mSets[ALLIANCE_Ally].Add(k);
            for (const auto& u:s.units) {
                auto* unit=frame->FindUnit({u.id});
                if (visible.size()%5==0) unit->mSelectionSets.emplace("5");
                visible.push_back(unit);
            }
            visible.push_back(nullptr);
        }
        orders.cursorTarget.Set(visible[s.hover]);
        draw::Camera camera;
        camera.matrices.projection=camera.matrices.view={{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
        camera.scaled=s.scaled;
        camera.pixel={0,0,0,.03125f};
        camera.size={s.width,s.height};
        draw::LifeBarSettings options;
        options.enabled=s.enabled;
        options.nisEnabled=s.nis;
        options.forceEnemy=s.force;
        options.style.distance=s.cutoff;
        options.names=s.tick%7!=2;
        options.groups=s.tick%11!=4;
        Target batch;
        draw::DrawLifeBars(batch,*frame,orders,
            {camera,s.focus,U(s.viewer),s.fraction,s.showAttached,s.suppressText},visible,options);
        batch.PrintResult();
    }
};
} // namespace barpass

int main(int argc,char** argv) {
    barpass::Native n;
    return barpass::Run(argc,argv,[&](const auto& s){ n.Check(s); });
}
