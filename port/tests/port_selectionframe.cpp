// Hidden Direct3D integration test. Present a synthetic player frame over a supplied map.
#include "terrain_frame_native.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/UserFrame.h"
#include "scm_fixture.h"

namespace selectionframe {
using namespace terrainframe;

static std::shared_ptr<RScmResource> Mesh() {
    using namespace scmtest;
    Generate(3);
    auto* vertices=file.data()+Get(file.data()+16);
    const gpg::Vector3 corners[]={{-1,0,-1},{1,2,1}};
    for (unsigned i=0;i<Get(file.data()+24);++i)
        std::memcpy(vertices+sizeof(ScmVertex)*i,&corners[i%2],12);
    auto mesh=RScmResource::Create("selection.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
    Require(bool(mesh),"Synthetic selection mesh");
    return mesh;
}

struct Rules final : RRuleGameRules {
    int next=0;
    EntityCategory selectable;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* key) const override {
        return !std::strcmp(key,"SELECTABLE") ? selectable : RRuleGameRules::LookupCategory(key);
    }
};

struct Scene final : draw::SceneGeometry {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};
    Rules rules;
    RUnitBlueprint bp{"testunit",&rules};
    std::unique_ptr<UserFrameReceiver> frame;
    draw::UnitOverlay overlay;
    gpg::Vector3 focus{};
    bool bars=false,labels=false;
    gpg::Vector3 positions[5]{};

    Scene(Library& library,const STIMap& map,gpg::Vector3 center) : overlay(library) {
        orders.rules=&rules;
        focus=center;
        bp.mLifeBarRender=true;
        bp.mLifeBarSize=4.5f;
        bp.mLifeBarHeight=.3f;
        bp.mSelectionSizeX=3;
        bp.mSelectionSizeZ=3;
        bp.mDisplay.mUniformScale=1;
        rules.selectable.Add(bp);
        frame=std::make_unique<UserFrameReceiver>(orders,map.Width(),map.Height());
        SimFrame data;
        data.mFocusArmy=0;
        data.mNewArmies.resize(3);
        data.mResearchDefinitions.resize(3);
        for (unsigned j=0;j<3;++j) data.mNewArmies[j].mIndex=j;
        auto mesh=Mesh();
        const unsigned ids[]={1,2,0x100003,0x200004,0x100005};
        for (int j=0;j<5;++j) {
            auto& c=data.mNewUnits.emplace_back().mEntity;
            c.mEntity={ids[j]};
            c.mBlueprint=&bp;
            auto& update=data.mUpdates.mEntities.emplace_back();
            update.mId=c.mEntity;
            auto& d=update.mData;
            auto p=center;
            p.x+=float(j-2)*8;
            p.y=map.SurfaceHeight(p.x,p.z)+1.25f;
            positions[j]=p;
            d.mTransform28=d.mTransform44={{1,0,0,0},p};
            d.mUnknown0C={1,1,1};
            d.mUnknown60=1;
            d.mScmResource=mesh;
        }
        frame->Apply(data);
        frame->Player().Army(0)->mVariable.mSets[ALLIANCE_Enemy].Add(1);
        auto unit=[&](int i){ return frame->FindUnit({ids[i]}); };
        view.selected[ids[0]].Set(unit(0));
        orders.cursorTarget.Set(unit(1));
        unit(2)->mFlags698=0x10;
        for (int i=0;i<4;++i) {
            unit(i)->mFlags698|=8;
            unit(i)->mHealth=float(100-i*30);
            unit(i)->mMaxHealth=100;
        }
        unit(0)->mUnitVariable.mUnknown78[0]="Primary";
        unit(0)->mSelectionSets.emplace("1");
        unit(1)->mUnitVariable.mUnknown78[1]="Other";
        unit(2)->mUnitVariable.mUnknown2C={{-1,6,10,.4f}};
        unit(3)->mUnitVariable.mUnknown2C[0]=.85f;
        for (int i=2;i<5;++i) overlay.selection.highlighted[ids[i]].Set(unit(i));
    }
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera&,gal::RenderTarget*,bool,unsigned) override {}
    void Opaque(const draw::Camera&,const draw::TerrainTargets&) override {}
    void Blended(const draw::Camera& camera,const draw::TerrainTargets&) override {
        Require(overlay.DrawSelection(camera,*frame,orders,1,.025f),"Selection graphics resources");
        draw::LifeBarSettings settings;
        settings.enabled=bars;
        settings.forceEnemy=true;
        Require(overlay.DrawBars(*frame,orders,{camera,focus,0,1,false,!labels},settings),"Life bar graphics");
        Require(overlay.barCount==(bars?4u:0u),"Unexpected visible bar count");
    }
};

static void Render(World& world,gal::DeviceD3D9& renderer,const char* output) {
    Textures pool(world,true);
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,renderer,pool.resources,library),"Terrain geometry");
    draw::TerrainView target;
    Require(target.Resize(renderer,width,height),"Selection targets");
    const float x=world.map->Width()*.5f,z=world.map->Height()*.5f;
    gpg::Vector3 center{x,world.map->SurfaceHeight(x,z),z};
    CameraImpl camera(world.map->Width(),world.map->Height());
    ConfigureWorldCamera(camera,*world.map,{0,0},{float(width),float(height)},&center,68);
    Scene scene(library,*world.map,center);
    auto render=[&](bool enabled,bool circular,const char* name) {
        scene.overlay.selection.enabled=enabled;
        scene.overlay.selection.style.params.circular=circular;
        draw::TerrainFrame frame;
        frame.time=1;
        frame.focusDistance=camera.EyeRange();
        Require(target.Draw(renderer,library,pool.resources,gpu,*world.terrain,*world.environment,
                            camera.View(),frame,backdrop,{},&scene),"Selection scene");
        Require(scene.overlay.bracketCount==(enabled?4u:0u),"Expected four visible indicators");
        return Readback(renderer,target.Color(),name);
    };
    auto before=render(false,false,nullptr);
    auto marked=render(true,false,nullptr);
    Require(marked==render(true,false,nullptr),"Selection frame stability");
    auto circular=render(true,true,nullptr);
    Require(before==render(false,false,nullptr),"Selection render state leaked");
    scene.bars=true;
    auto bars=render(true,false,nullptr);
    scene.labels=true;
    auto labels=render(true,false,output);
    Require(labels==render(true,false,nullptr),"Label stability");
    unsigned barPixels=0,textPixels=0;
    for (std::size_t i=0;i<before.size();++i) {
        barPixels+=marked[i]!=bars[i];
        textPixels+=bars[i]!=labels[i];
    }
    std::printf("Life bar pixels %u, text pixels %u\n",barPixels,textPixels);
    Require(barPixels>200 && textPixels>50,"Invisible life bars or labels");
    scene.bars=false;
    Require(before==render(false,false,nullptr),"Life bar state leaked");
    library.Verify();
    unsigned changed=0,rotated=0;
    for (std::size_t i=0;i<before.size();++i) {
        changed+=before[i]!=marked[i];
        rotated+=marked[i]!=circular[i];
    }
    std::printf("Selection indicators 4, changed RGB pixels %u, circular difference %u\n",changed,rotated);
    Require(changed>128 && rotated>128,"Selection did not draw");
    // Inspect each projected unit separately. An empty atlas sector or a
    // missing texture bind must fail even if the other three drew correctly.
    for (int j=0;j<5;++j) {
        auto p=camera.View().Project(scene.positions[j]);
        unsigned different=0,red=0,yellow=0,barArea=0,textArea=0,cyan=0,orange=0;
        for (int y=int(p.y)-60;y<int(p.y)+60;++y)
            for (int x=int(p.x)-70;x<int(p.x)+70;++x) {
                if (unsigned(y)>=height || unsigned(x)>=width) continue;
                auto i=width*y+x;
                if (labels[i]!=bars[i]) ++textArea;
                if (bars[i]!=marked[i]) {
                    ++barArea;
                    unsigned r=bars[i]>>16,g=(bars[i]>>8)&255,b=bars[i]&255;
                    cyan+=b>r+96 && g>r+96;
                    orange+=r>g+48 && g>b+48;
                }
                if (marked[i]==before[i]) continue;
                ++different;
                unsigned r=marked[i]>>16,g=(marked[i]>>8)&255,b=marked[i]&255;
                red+=r>g+48 && r>b+48;
                yellow+=r>b+48 && g>b+48;
            }
        Require(j<4 ? different>32 : different==0,"Indicator visibility");
        Require(j<4 ? barArea>100 : barArea==0,"Bar visibility");
        Require(j<2 ? textArea>8 : textArea==0,"Label visibility");
        if (j==2) {
            Require(red>20,"Enemy texture");
            Require(cyan>16 && orange>16,"Shield and progress bars");
        }
        if (j==3) Require(yellow>20,"Neutral texture");
    }
}
} // namespace selectionframe

int main(int argc,char** argv) {
    if (argc!=5) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        terrainframe::Archive files(argv[1],argv[2]);
        terrainframe::Display display;
        auto& renderer=display.Open();
        terrainframe::World world(argv[4]);
        selectionframe::Render(world,renderer,argv[3]);
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Selection frame failed at %s\n",error.what());
        return 1;
    }
}
