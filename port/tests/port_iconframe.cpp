// Offscreen strategic-icon check using supplied game textures, a unit mesh,
// original color and icon scripts, and a synthetic camera-visible client frame.
#include "terrain_frame_native.h"
#include "blueprint_data.h"
#include "../src/moho/LuaReflect.h"
#include "gpg/Archive.h"
#include "../src/moho/SelectionLua.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/GameColors.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/UnitScene.h"
#include "../src/moho/ViewportIndicators.h"
#include "../src/moho/ViewportOrders.h"
#include "../src/moho/UICommandGraph.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UserFrame.h"

namespace iconframe {
using namespace terrainframe;

constexpr unsigned count=12;
struct Rules final : RRuleGameRules {
    int next=0;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Scene final : draw::SceneGeometry,draw::IndicatorLayers,draw::ViewportOrderTarget {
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
    draw::UnitOverlay overlay;
    draw::UnitScene* models=nullptr;
    const STIMap& terrain;
    CSimResources deposits;
    enum Pass { IconPass,ResourcePass,Brackets,BarPass,BuildPass } pass=IconPass;
    ScriptState blueprint;
    RUnitBlueprint bp{"uul0001",&rules},tower{"uub0101",&rules};
    RMeshBlueprint display{"/units/uef/uul0001/uul0001_mesh.bp",&rules};
    std::unique_ptr<UserFrameReceiver> frame;
    gpg::Vector3 focus;
    bool enabled=false,teams=false;
    draw::ViewportIndicators viewport;
    draw::CommandGraphSession graphSession;
    UserWorldView world{orders};
    WorldOrderServices services;
    std::shared_ptr<UICommandGraph> held;
    draw::ViewportOrders orderLayer{graphSession,held};
    draw::OrderVisibility visibility;
    draw::StrategicIconSettings settings;
    gpg::Vector3 positions[count]{};

    Scene(Library& library,const STIMap& map,gpg::Vector3 center,const char* source)
        : overlay(library),terrain(map),focus(center) {
        int x=int(center.x),z=int(center.z);
        deposits.Add(RESTYPE_Mass,{x-21,z+3,x-19,z+5});
        deposits.Add(RESTYPE_Hydrocarbon,{x+19,z+3,x+21,z+5});
        {
            ScriptState ui;
            GameColors colors;
            Require(DoScript(ui.Get(),"/lua/ui/game/strategicIcons.lua"),"Icon module");
            Require(!ui.Run("function import(path) assert(path=='/lua/ui/game/strategicIcons.lua'); "
                            "return _G end","@module"),"UI icon import");
            auto& state=overlay.LoadIcons(colors.Environment(),ui.Get());
            for (auto& t:state.icons.generic) Require(bool(t),"Generic icon");
            Require(state.icons.pause && state.icons.stunned,"Status symbols");
            Require(state.colors.self && state.colors.unidentified,"Icon palette");
        }
        {
            auto* L=blueprint.Get();
            std::unique_ptr<FILE,decltype(&std::fclose)> file(std::fopen(source,"rb"),&std::fclose);
            std::string member,kind;
            Require(file && bpdata::Read(file.get(),L,member,kind) && kind=="UnitBlueprint","Commander input");
            LuaObject values(L,-1);
            lua_pop(L,1);
            Require(REF_FromLua(values,gpg::REF_MakeDynamic(&bp),true),"Commander fields");
            Require(bpdata::Read(file.get(),L,member,kind) && kind=="UnitBlueprint","Tower input");
            LuaObject footprint(L,-1);
            lua_pop(L,1);
            Require(REF_FromLua(footprint,gpg::REF_MakeDynamic(&tower),true),"Tower fields");
            Require(tower.mFootprint.mSizeX && tower.mFootprint.mSizeZ,"Tower footprint");
            Require(bpdata::Read(file.get(),L,member,kind) && kind=="MeshBlueprint","Commander mesh input");
            LuaObject meshFields(L,-1);
            lua_pop(L,1);
            Require(REF_FromLua(meshFields,gpg::REF_MakeDynamic(&display),true),"Commander material sets");
            display.mSource="/units/uef/uul0001/uul0001_mesh.bp";
            display.PostLoad(DISK_GetFileSystem());
            Require(!display.mLODs.empty(),"Commander mesh detail");
        }
        bp.REntityBlueprint::PostLoad(overlay.ResourceHost(),overlay.Textures());
        Require(bp.mLifeBarRender && bp.mLifeBarOffset>0 && bp.mSelectionSizeX>0,"Commander settings");
        for (auto& t:bp.mStrategicIcons) Require(bool(t),"Commander icon");
        auto path=Resolve("/units/UEF/UUL0001/UUL0001_LOD0.win.scm");
        auto bytes=DISK_ReadFile(path.c_str());
        auto mesh=RScmResource::Create(path.c_str(),gpg::CopyMemBuffer(bytes.mBegin,bytes.Size()));
        Require(bool(mesh),"Commander mesh");
        orders.rules=&rules;
        frame=std::make_unique<UserFrameReceiver>(orders,map.Width(),map.Height());
        SimFrame data;
        data.mTick=112;
        data.mFocusArmy=0;
        data.mNewArmies.resize(4);
        data.mResearchDefinitions.resize(4);
        for (unsigned j=0;j<4;++j) data.mNewArmies[j].mIndex=j;
        for (unsigned i=0;i<count;++i) {
            auto& c=data.mNewUnits.emplace_back().mEntity;
            c.mEntity={((i%4)<<20)+i+1};
            c.mBlueprint=&bp;
            auto& update=data.mUpdates.mEntities.emplace_back();
            update.mId=c.mEntity;
            auto& d=update.mData;
            auto p=center;
            p.x+=(float(i%4)-1.5f)*10;
            p.z+=(float(i/4)-1)*9;
            p.y=map.SurfaceHeight(p.x,p.z)+1;
            positions[i]=p;
            d.mTransform28=d.mTransform44={{1,0,0,0},p};
            d.mUnknown60=1;
            d.mUnknown0C={1,1,1};
            d.mUnknown1C[0]=float(100-7*i);
            d.mUnknown1C[1]=100;
            d.mLayer=LAYER_Land;
            d.mScmResource=mesh;
            d.mMesh=&display;
            d.mVisibility=VIZMODE_Intel;
            d.mUnknown119=true;
            auto& unit=data.mUpdates.mUnits.emplace_back();
            unit.mId=c.mEntity;
            unit.mUnknown458=i==6 || i==7?0:0x18;
            unit.mData.mFlags68[3]=i==8;
            unit.mData.mUnknown04[2]=i==9;
        }
        auto& constant=data.mUpdates.mNewCommands.emplace_back();
        constant.mId=71;
        constant.mBlueprint=&tower;
        auto& command=data.mUpdates.mCommands.emplace_back();
        command.mId=71;
        command.mData.mType=UNITCOMMAND_BuildMobile;
        auto p=center;
        p.x+=10.f;
        p.z+=5.f;
        p.y=map.SurfaceHeight(p.x,p.z)+.1f;
        command.mData.mTarget={STITARGET_Position,{0xf0000000u},p};
        frame->Apply(data);
        viewport.frame=frame.get();
        services.map=&terrain;
        constexpr unsigned colors[]={0xfffcfb21,0xff593cf7,0xff08fca1,0xffff9e4d};
        for (unsigned i=0;i<4;++i) {
            auto& army=frame->Player().Army(i)->mVariable;
            army.mArmyColor=army.mPlayerColor=colors[i];
            army.mPlayerColor2=colors[(i+1)%4];
        }
        auto& self=frame->Player().Army(0)->mVariable;
        self.mSets[ALLIANCE_Enemy].Add(1);
        self.mSets[ALLIANCE_Ally].Add(2);
        self.mSets[ALLIANCE_Ally].Add(0);
        view.selected[5].Set(frame->FindUnit({5}));
        orders.cursorTarget.Set(frame->FindUnit({0x100006}));
    }
    void Flash() {
        LuaInitGroups groups;
        draw::SelectionLuaBindings binding(groups,orders,overlay.selection);
        ScriptState ui;
        groups.user.Apply(ui.Get());
        Require(!ui.Run("AddBlinkyBox(1,1,0,3)","@flash"),"Scripted selection");
    }
    bool ProjectDecals(const draw::Camera&,unsigned,draw::TerrainTargets&) override { return false; }
    void Depth(const draw::Camera& camera,gal::RenderTarget* fog,bool water,unsigned mask) override {
        if (models) models->Depth(camera,fog,water,mask);
    }
    void Opaque(const draw::Camera& camera,const draw::TerrainTargets& targets) override {
        if (models) models->Opaque(camera,targets);
    }
    void Blended(const draw::Camera& camera,const draw::TerrainTargets& targets) override {
        if (models) models->Blended(camera,targets);
        if (!enabled) return;
        if (pass>=Brackets)
            Require(overlay.DrawSelection(camera,*frame,orders,1,.025f),"Selection shader");
        viewport.drawResources=pass>=ResourcePass;
        viewport.Draw(*this,0,1,.025f);
    }

    void Resources(UserFrameReceiver&,const draw::Camera& camera) override {
        Require(overlay.DrawResources(camera,deposits,terrain,1,{true,0,1}),"Resource shader");
    }
    void Icons(UserFrameReceiver& player,const CameraImpl& c,float fraction) override {
        draw::StrategicIconFrame icons{c.View(),c.Focus(),0,fraction,teams,c.Distance(),c.MaxDistance(),{}};
        Require(overlay.DrawIcons(player,orders,icons,settings),"Strategic icon shader");
    }
    void Bars(UserFrameReceiver& player,const CameraImpl& c,float fraction,bool hide) override {
        if (pass<BarPass) return;
        draw::LifeBarSettings bars;
        bars.forceEnemy=true;
        Require(overlay.DrawBars(player,orders,{c.View(),c.Focus(),0,fraction,false,hide},bars),"Bar shader");
    }
    void Orders(std::uintptr_t context,float fraction,float elapsed) override {
        orderLayer.Draw(viewport,*this,visibility,context,fraction,elapsed);
    }
    bool ShiftDown() override { return pass>=BuildPass; }
    std::shared_ptr<UICommandGraph> NewGraph(UserFrameReceiver&) override {
        auto graph=std::make_shared<UICommandGraph>(orders,world,services);
        graph->Show(true);
        return graph;
    }
    void DrawGraph(UICommandGraph& graph,const draw::Camera&,std::uintptr_t,float) override {
        Require(graph.Visible() && &graph==held.get(),"Command graph");
    }
    void DrawBuildOrders(UserFrameReceiver&,const draw::Camera& camera) override {
        Require(overlay.DrawBuildOrders(camera,orders,terrain),"Build footprint shader");
    }
    // No projectiles, economy text, debug geometry or mouse cursor in this fixture.
    void Projectiles(UserFrameReceiver&,const CameraImpl&,float,float) override {}
    void ProjectileArcs(UserFrameReceiver&,const draw::Camera&,float) override {}
    void Economy(const CameraImpl&,float) override {}
    void PrepareCursor(const CameraImpl&) override {}
    void DrawCursor(const CameraImpl&) override {}
    void SelectionMeshes(const CameraImpl&,float) override { std::abort(); }
    void CullVolume(const CameraImpl&) override { std::abort(); }
    void InterpolatedSphere(const CameraImpl&) override { std::abort(); }
    void RenderSpatialDB(const CameraImpl&) override { std::abort(); }
    void SessionSpatialDB(UserFrameReceiver&,const CameraImpl&) override { std::abort(); }
};

static unsigned Changed(const Snapshot& a,const Snapshot& b) {
    unsigned pixels=0;
    for (std::size_t i=0;i<a.size();++i) pixels+=a[i]!=b[i];
    return pixels;
}

static void Render(World& world,gal::DeviceD3D9& renderer,const char* output,const char* source,const char* mapName) {
    Textures pool(world,true);
    Library library;
    TerrainRenderData gpu;
    Require(gpu.Upload(*world.terrain,renderer,pool.resources,library),"Terrain geometry");
    draw::TerrainView target;
    Require(target.Resize(renderer,width,height),"Terrain targets");
    float x=world.map->Width()*.5f,z=world.map->Height()*.5f;
    gpg::Vector3 center{x,world.map->SurfaceHeight(x,z),z};
    CameraImpl camera(world.map->Width(),world.map->Height());
    ConfigureWorldCamera(camera,*world.map,{0,0},{float(width),float(height)},&center,68);
    Scene scene(library,*world.map,center,source);
    scene.viewport.camera=&camera;
    auto drawFrame=[&](bool enabled,bool teams,const char* name=nullptr) {
        scene.enabled=enabled;
        scene.teams=teams;
        draw::TerrainFrame frame;
        frame.time=1;
        frame.focusDistance=camera.EyeRange();
        Require(target.Draw(renderer,library,pool.resources,gpu,*world.terrain,*world.environment,
                            camera.View(),frame,backdrop,{},&scene),"Icon scene");
        if (enabled) {
            bool all=scene.settings.always || camera.Distance()>=scene.settings.zoomDistance;
            unsigned expected=scene.settings.enabled?(all?count:4u):2u;
            Require(scene.overlay.IconCount()==expected,"Icon count");
        }
        return Readback(renderer,target.Color(),name);
    };
    auto background=drawFrame(false,false);
    draw::UnitScene units(renderer,library,pool.resources,*world.map);
    Require(units.LoadLighting(std::string("/maps/")+mapName),"Unit lighting");
    auto updateModels=[&] {
        Require(units.Update(*scene.frame,scene.overlay.ResourceHost(),camera.View(),1),"Unit geometry");
        for (int i=0;i<3000 && !units.Ready();++i) Sleep(2);
        Require(units.Ready(),"Unit textures");
    };
    updateModels();
    scene.models=&units;
    auto base=drawFrame(false,false);
    auto stats=units.Counts();
    unsigned modelPixels=Changed(background,base);
    std::printf("Unit models %u, groups %u, depth %u, opaque %u, blended %u, pixels %u\n",
                stats.models,stats.groups,stats.depth,stats.opaque,stats.blended,modelPixels);
    Require(units.Good() && stats.models==count-2 && stats.groups==4 && stats.opaque==10 && modelPixels,
            "Visible commander models");
    auto nearby=drawFrame(true,false);
    Require(Changed(base,nearby)>0,"Unidentified and status icons at normal zoom");
    scene.settings.always=true;
    auto army=drawFrame(true,false);
    auto team=drawFrame(true,true);
    Require(team==drawFrame(true,true),"Stable icon output");
    scene.settings.enabled=false;
    auto status=drawFrame(true,true);
    scene.settings.enabled=true;
    scene.pass=Scene::ResourcePass;
    auto resources=drawFrame(true,true);
    Require(scene.overlay.ResourceCount()==2,"Resource count");
    scene.pass=Scene::Brackets;
    auto brackets=drawFrame(true,true);
    Require(scene.overlay.bracketCount!=0,"Selection count");
    scene.pass=Scene::BarPass;
    auto bars=drawFrame(true,true);
    Require(scene.overlay.barCount!=0,"Life bar count");
    scene.Flash();
    auto flashed=drawFrame(true,true);
    Require(flashed==drawFrame(true,true),"Stable combined overlay");
    scene.pass=Scene::BuildPass;
    auto builds=drawFrame(true,true,output);
    Require(scene.held && scene.overlay.BuildCount()==1,"One pending footprint");
    Require(builds==drawFrame(true,true),"Stable pending build");
    scene.visibility.paused=true;
    Require(flashed==drawFrame(true,true) && !scene.held,"Paused order suppression");
    scene.visibility.paused=false;
    Require(builds==drawFrame(true,true) && scene.held,"Order graph recreation");
    UserCommandTarget edit;
    edit.type=STITARGET_Position;
    edit.position=center;
    edit.position.x-=10.f;
    edit.position.z+=5.f;
    edit.position.y=world.map->SurfaceHeight(edit.position.x,edit.position.z)+.1f;
    auto& command=*scene.commands.Find(71);
    command.SetTarget(2,edit);
    auto retargeted=drawFrame(true,true);
    command.SetType(3,UNITCOMMAND_Move);
    Require(flashed==drawFrame(true,true) && !scene.overlay.BuildCount(),"Order type edit");
    unsigned footprint=Changed(flashed,builds),moved=Changed(builds,retargeted);
    std::printf("Pending footprint pixels %u, retargeted %u\n",footprint,moved);
    Require(footprint && moved>footprint,"Missing build footprint");
    Require(base==drawFrame(false,false),"Strategic icon state restored");
    scene.models=nullptr;
    Require(background==drawFrame(false,false),"Terrain restored after unit rendering");
    // Check the unforced transition at ui_ClumpingZoomDist in both directions.
    scene.pass=Scene::IconPass;
    scene.settings.always=false;
    scene.models=&units;
    Require(scene.settings.useZoom && scene.settings.zoomDistance==320.f,"Original zoom threshold");
    for (float zoom:{319.f,320.f,68.f}) {
        ConfigureWorldCamera(camera,*world.map,{0,0},{float(width),float(height)},&center,zoom);
        Require(camera.Distance()==zoom,"Camera zoom");
        updateModels();
        auto terrainUnits=drawFrame(false,false);
        auto hud=drawFrame(true,false);
        unsigned changed=Changed(terrainUnits,hud);
        std::printf("Zoom %.0f icons %u, changed pixels %u\n",double(zoom),scene.overlay.IconCount(),changed);
        Require(changed && units.Good(),"Zoomed icon pass");
        if (zoom==68) Require(base==terrainUnits && nearby==hud,"Restored close view");
    }
    auto res=Changed(team,resources),box=Changed(resources,brackets),hp=Changed(brackets,bars);
    auto blink=Changed(bars,flashed);
    std::printf("Combined overlay differences deposits %u, brackets %u, bars %u, flash %u\n",
                res,box,hp,blink);
    Require(res>0 && box>0 && hp>0 && blink>0,"Missing combined overlay");
    auto distance=Changed(base,army),tint=Changed(army,team),remaining=Changed(base,status);
    std::printf("Icon pixels %u, team color differences %u, status-only pixels %u\n",
                distance,tint,remaining);
    Require(distance>=200 && tint>=40 && remaining>=20,"Missing visible strategic icons");
    for (auto& pos:scene.positions) {
        auto pixel=camera.View().Project(pos);
        unsigned changed=0;
        for (int row=int(pixel.y)-12;row<=int(pixel.y)+12;++row)
            for (int col=int(pixel.x)-12;col<=int(pixel.x)+12;++col)
                if (unsigned(row)<height && unsigned(col)<width)
                    changed+=base[width*row+col]!=team[width*row+col];
        Require(changed>=8,"Missing projected icon");
    }
}
} // namespace iconframe

int main(int argc,char** argv) {
    if (argc!=6) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        terrainframe::Archive files(argv[1],argv[2]);
        Moho::DISK_GetFileSystem()->AddSearchPath("lua","/lua",true);
        Moho::UNIT_RegisterBlueprintReflection();
        Moho::MESH_RegisterReflection();
        gpg::SER_RunHelpers();
        terrainframe::Display display;
        auto& renderer=display.Open();
        terrainframe::World world(argv[4]);
        iconframe::Render(world,renderer,argv[3],argv[5],argv[4]);
    } catch (const std::exception& error) {
        std::fprintf(stderr,"Icon frame failed at %s\n",error.what());
        return 1;
    }
}
