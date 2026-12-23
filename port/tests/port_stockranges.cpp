#include "stock_player_ranges.h"
#include "../src/moho/UIFocusLua.h"
#include "../src/moho/ConstructionLua.h"
#include "../src/moho/GameRules.h"
#include "stock_play_audio.h"
#include "../src/moho/UserSessionLua.h"
#include "../src/moho/WorldCursorLua.h"
#include "stock_objective.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/UserPanel.h"
#include <cmath>
#include "gpg/RenderTargets.h"

namespace stockranges {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
struct Target final : gpg::gal::RenderTarget {
    Target(unsigned w,unsigned h):RenderTarget({w,h,2}) {}
    void Bind(unsigned) override { std::abort(); }
    void* GetDC() const override { std::abort(); }
};
struct Capture final : RangeLayers {
    stockplay::PlayerRanges& ranges;
    Target& first=ranges.masks.temporary[0];
    Target& second=ranges.masks.visibility[0];
    Target vision=std::make_shared<stockranges::Target>(512,512);
    struct Sample { gpg::Vector4 color; RangeRing ring; bool cutout; };
    std::vector<Sample> samples;
    unsigned offsets=0;
    explicit Capture(stockplay::PlayerRanges& ranges):ranges(ranges) {
        first=std::make_shared<stockranges::Target>(512,512);
        second=std::make_shared<stockranges::Target>(512,512);
    }
    void Draw(const gpg::Vector4& color,const RangeRings& rings,bool cutout) override {
        if (!rings.values.empty()) ++ranges.renderer.pass;
        for (const auto& ring:rings.values) {
            samples.push_back({color,ring,cutout});
        }
    }
    unsigned Width(unsigned) override { return 1280; }
    unsigned Height(unsigned) override { return 720; }
    void Offset(float x,float y) override {
        Require(x==(offsets?.5f/1280:.5f/512) && y==(offsets?.5f/720:.5f/512),"range offset");
        ++offsets;
    }
    void Submit(float distance) {
        offsets=0;
        samples.clear();
        draw::TerrainTargets inputs;
        inputs.depth=inputs.fogIntel=vision.get();
        draw::RangeProjection project=[&](draw::TerrainTargets& targets) {
            return ranges.Submit(*this,targets,distance,1);
        };
        Require(project(inputs),"range projection");
        const unsigned pass=ranges.renderer.pass;
        Require(inputs.depth==vision.get() && vision.use_count()==1,"visibility retained");
        Require(inputs.fogIntel==(pass?(pass&1?first:second).get():nullptr),"range layer parity");
        Require(offsets==(ranges.Enabled()?2u:0u) && first.use_count()==1 && second.use_count()==1,
                "range targets");
    }
};
struct Host { HWND window=nullptr;bool quit=false; };
struct View {
    const STIMap& map;
    CameraImpl controller{map.Width(),map.Height()};
    void Focus(float x,float z,float distance) {
        gpg::Vector3 p{x,map.SurfaceHeight(x,z),z};
        ConfigureWorldCamera(controller,map,{0,0},{float(terrainframe::width),float(terrainframe::height)},&p,distance);
    }
};

void Play(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    UIFocusBindings focus{s.groups,s.orders};
    ui::ConstructionBindings construction{s.groups,&s.construction};
    stockplay::PlayerLayers layers;
    stockplay::AudioScripts sounds{s.groups};
    UserSessionLuaBindings times{s.groups,s.orders};
    s.Prepare("",[&](const SimFrame&) { sounds.Tick(); },nullptr,[&](lua_State* L) {
        layers.InitializeSkirmish(L);
        sounds.Install(L,false,true);
    });
    Host host;
    View view{*s.sim.mMap};
    view.Focus(s.initialFocus.x,s.initialFocus.z,55);
    stockplay::PlayerControls<Host,View> controls{host,s,view};
    controls.BindKeys();
    s.frameServices.cameras=&CameraList::Get();
    UserPanel units(s.L,s.orders);
    Script(s.L,"function CurrentTime() return GetGameTimeSeconds() end");
    WorldCursorLua pointer(s.widget,s.input,s.world,s.services,s.cursorState,&s.orders);
    stockobjective::Assets assets;
    ui::GameHud hud(assets);
    if (!hud.Load(s.L,terrainframe::width,terrainframe::height,true)) throw std::runtime_error(hud.Error());
    auto* L=s.L;
    Script(L,"assert(not import('/lua/ui/game/multifunction.lua').ToggleMilitary)");
    stockplay::PlayerRanges ranges{s};
    ranges.Bind();
    Script(L,R"lua(
        local panel=import('/lua/ui/game/multifunction.lua')
        assert(panel.ToggleMilitary and panel.ToggleIntel and panel.ToggleStrategicView)
        assert(type(SetOverlayFilters)=='function' and type(SetOverlayFilter)=='function')
    )lua");
    auto key=[&](unsigned code) {
        controls.Key(VK_CONTROL,true,0);
        controls.Key(code,true,0);
        controls.Key(code,true,1u<<30);
        controls.Key(code,false,0);
        controls.Key(VK_CONTROL,false,0);
        Require(!lua_gettop(L),"control key stack");
    };
    auto step=[&](int count=1) {
        for (int i=0;i<count;++i) {
            client.Advance();
            units.AttachUnits();
            Require(!lua_gettop(L) && !lua_gettop(sim.mLua),"range tick stacks");
        }
    };
    auto inspect=[&](bool military,bool intel,bool strategic,std::vector<std::string> expected) {
        ranges.Refresh();
        const auto& active=ranges.renderer.active;
        const auto& names=ranges.filters.OverlayNames();
        std::printf("filters tick %d W %d I %d O %d",sim.mTick,
            GetUserOption(L,"allmilitary"),GetUserOption(L,"allintel"),GetUserOption(L,"strategic_overlay"));
        for (const auto& name:names) std::printf(" %s",name.c_str());
        std::puts("");
        Require(names==expected && names.size()==active.size(),"range filter names");
        for (size_t i=0;i<names.size();++i)
            Require(names[i]==active[i].name,"range filter order");
        Require(GetUserOption(L,"allmilitary")==military && GetUserOption(L,"allintel")==intel &&
                GetUserOption(L,"strategic_overlay")==strategic && ranges.strategic.Requested()==strategic,"stock option changed");
    };
    const auto& filters=ranges.renderer.filters;
    Require(filters.size()==6,"range overlay definitions");
    const auto& attack=filters.at("Maximum");
    Require(std::abs(attack.normal.x-185*.003921f)<.0001f && attack.cutout &&
            attack.inner.x==.02f && attack.inner.y==2 && attack.outer.x==.04f && attack.outer.y==4 &&
            !filters.at("WaypointAbility").cutout,"range parameters");
    Capture capture(ranges);
    auto* commander=s.receiver.FindUnit({0});
    Require(commander!=nullptr,"commander for range selection");
    s.Select(*commander);
    Require(s.cursorState.current.target.Get()==commander,"commander rollover");
    auto checkRing=[&](unsigned index,const gpg::Vector4& color,float lo,float hi) {
        Require(index<capture.samples.size(),"missing range sample");
        auto& sample=capture.samples[index];
        auto& point=commander->mPosition;
        Require(sample.cutout && sample.color.x==color.x && sample.color.y==color.y &&
                sample.color.z==color.z && sample.color.w==color.w &&
                sample.ring.minRadius==lo && sample.ring.maxRadius==hi &&
                std::abs(sample.ring.x-point.x)<.01f && std::abs(sample.ring.z-point.z)<.01f,
                "commander range, center or color");
    };
    auto empty=[&] {
        capture.Submit(65);
        Require(capture.samples.empty() && !ranges.renderer.pass,"range pass must be empty");
    };
    const auto& radar=filters.at("Radar");
    inspect(false,false,true,{"WaypointAbility"});
    empty();
    std::puts("six stock definitions and empty initial pass verified");
    key('W');
    step();
    inspect(true,false,true,{"WaypointAbility","Maximum","Shields"});
    capture.Submit(65);
    Require(capture.samples.size()==2 && ranges.renderer.pass==2,"weapon passes");
    checkRing(0,attack.selected,3,20);
    checkRing(1,attack.rollover,3,20);
    s.cursorState.current.target.Set(nullptr);
    capture.Submit(65);
    Require(capture.samples.size()==1 && ranges.renderer.pass==1,"selected weapon pass");
    checkRing(0,attack.selected,3,20);
    s.cursorState.current.target.Set(commander);
    using Settings=draw::SceneRenderSettings;
    s.frameServices.uiHidden=true;
    empty();
    s.frameServices.uiHidden=false;
    Settings::ui=false;
    empty();
    Settings::ui=true;
    Settings::ranges=false;
    empty();
    Settings::ranges=true;
    std::puts("weapon radii 3 to 20, odd and even masks and hidden passes verified");
    key('I');
    step();
    inspect(true,true,true,{"WaypointAbility","Maximum","Shields","Radar","Sonar","AllIntel"});
    capture.Submit(65);
    Require(capture.samples.size()==4 && ranges.renderer.pass==4,"combined range passes");
    checkRing(0,attack.selected,3,20);
    checkRing(1,radar.selected,0,60);
    checkRing(2,attack.rollover,3,20);
    checkRing(3,radar.rollover,0,60);
    std::puts("radar radius 60 with original selected and hovered colors verified");
    key('W');
    step();
    inspect(false,true,true,{"WaypointAbility","Radar","Sonar","AllIntel"});
    capture.Submit(65);
    Require(capture.samples.size()==2,"radar alone");
    checkRing(0,radar.selected,0,60);
    checkRing(1,radar.rollover,0,60);
    key('W');
    step();
    inspect(true,true,true,{"WaypointAbility","Radar","Sonar","AllIntel","Maximum","Shields"});
    capture.Submit(65);
    Require(capture.samples.size()==4,"combined filter order");
    checkRing(0,radar.selected,0,60);
    checkRing(1,attack.selected,3,20);
    checkRing(2,radar.rollover,0,60);
    checkRing(3,attack.rollover,3,20);
    key('I');
    step();
    inspect(true,false,true,{"WaypointAbility","Maximum","Shields"});
    key('W');
    step();
    inspect(false,false,true,{"WaypointAbility"});
    empty();
    std::puts("Ctrl-W and Ctrl-I preserved filter ordering and cleared stale masks");
    key('O');
    step();
    inspect(false,false,false,{"WaypointAbility"});
    key('O');
    step();
    inspect(false,false,true,{"WaypointAbility"});
    empty();
    Script(L,"local event={} UIIssuedCommand(event) assert(issued==event and not playerPreviousIssued)");
    std::puts("Ctrl-O changed the strategic view request and retained command notifications");
    step(62);
    s.frameServices.cameras=nullptr;
    std::puts("stockranges passed");
}
} // namespace stockranges

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        return stockskirmish::Run(false,stockranges::Play,argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock range check failed at %s\n",e.what());
        return 1;
    }
}
