#include "stock_ping.h"
#include "../src/moho/BatchAtlas.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Orientation.h"
#include <limits>
#include "stock_play_audio.h"
#include "../src/moho/UserSessionLua.h"
#include "../src/moho/WorldCursorLua.h"
#include "stock_objective.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/UserPanel.h"
#include <cmath>

namespace stockping {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
// The real atlas writes DXT5 blocks into these in-memory sheets.
struct Sheet final : stockobjective::Sheet {
    std::vector<unsigned char> bytes;
    unsigned w,h;
    Sheet(unsigned width,unsigned height):bytes(width*height),w(width),h(height) {}
    gpg::Vector3 GetSize() const override { return {float(w),float(h),0}; }
    bool Lock(unsigned& pitch,void*& p) override { pitch=w*4;p=bytes.data();return true; }
    bool Unlock() override { return true; }
};
struct Assets final : stockobjective::Assets {
    std::shared_ptr<ID3DTextureSheet> CreateTexture(unsigned w,unsigned h,unsigned format,bool) override {
        Require(format==12,"atlas DXT5");
        return std::make_shared<Sheet>(w,h);
    }
};
struct Recorder final : PrimitiveBatch,IGlyphRenderer {
    BatchAtlas atlas;
    std::vector<std::string> names;
    std::weak_ptr<CD3DBatchTexture> firstRing;
    explicit Recorder(Assets& a):atlas(a) {}
    void Submit() override {}
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) override {
        auto* file=dynamic_cast<CD3DFileBatchTexture*>(texture.get());
        Require(file && file->data && file->border==1 && file->data->width==file->width+2 &&
                file->data->height==file->height+2,"real VFS bitmap");
        auto* bounds=atlas.Place(texture);
        Require(bounds!=nullptr,"atlas allocation");
        auto sheet=std::dynamic_pointer_cast<Sheet>(atlas.GetSheet());
        Require(bool(sheet),"atlas upload");
        const unsigned left=unsigned(bounds->left*atlas.Width())-file->border;
        const unsigned top=unsigned(bounds->top*atlas.Height())-file->border;
        auto* dest=sheet->bytes.data()+top*sheet->w+4*left;
        const auto& data=*file->data;
        const unsigned pitch=((data.width+3)/4)*16;
        for (unsigned row=0;row<(data.height+3)/4;++row)
            Require(!std::memcmp(dest+row*sheet->w*4,data.bytes.data()+row*pitch,pitch),"atlas DXT5 bytes");
        names.push_back(file->Name());
        if (file->Name().find("ring_yellow02-blur.dds")!=std::string::npos) firstRing=texture;
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,const TextureVertex& c,const TextureVertex& d) override {
        PrimitiveBatch::DrawQuad(a,b,c,d);
    }
    bool Contains(const std::string& part) const {
        return std::any_of(names.begin(),names.end(),[&](const auto& name) {
            return name.find(part)!=std::string::npos;
        });
    }
    void Reset() { Flush();names.clear(); }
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
    Assets assets;
    ui::GameHud hud(assets);
    if (!hud.Load(s.L,terrainframe::width,terrainframe::height,true)) throw std::runtime_error(hud.Error());
    stockplay::PlayerUnitText labels{s};
    auto& frame=*layers.frame;
    labels.Bind(frame,false);
    Script(s.L,"assert(not import('/lua/ui/game/ping.lua').DoPing)");
    stockplay::PlayerPings pings{s};
    pings.Bind(labels);
    Require(!pings.Active() && !labels.Active(),"clean world view");
    Script(s.L,R"lua(
        local ring='/textures/ui/common/game/marker/ring_yellow02-blur.dds'
        local w,h=GetTextureDimensions(ring)
        assert(w==198 and h==198)
        assert(not GetTextureDimensions('/missing-player-bitmap.dds'))
        local missing=campaignBitmap.Bitmap(campaignFrame,'/missing-player-bitmap.dds')
        assert(missing.BitmapWidth()==2 and missing.BitmapHeight()==2)
        missing:Destroy()
    )lua");
    frame.Collect();
    std::puts("player bitmap file and missing fallback passed");

    Recorder recorder(assets);
    auto key=[&](unsigned code) {
        controls.Key(code,true,0);
        controls.Key(code,false,0);
        Require(!lua_gettop(s.L),"ping key stack");
    };
    auto step=[&](unsigned beats=1) {
        for (unsigned i=0;i<beats;++i) {
            client.Advance();
            units.AttachUnits();
            pings.Advance(labels,.1f);
            Require(!lua_gettop(s.L) && !lua_gettop(sim.mLua),"ping tick stacks");
        }
    };
    auto verify=[&](const char* mode,const char* color,const char* mesh) {
        std::string script=R"lua(
            local item=assert(playerSync.ping and playerSync.ping[1])
            assert(item.Owner==GetFocusArmy()-1 and item.Owner==GetArmiesTable().focusArmy-1)
            assert(item.Lifetime==6 and item.Sound=='snd_UI_PC_Frontend_Select')
            assert(string.find(playerSync.sound,item.Sound,1,true))
            local point=GetMouseWorldPos()
            assert(item.Location[1]==point[1] and item.Location[2]==point[2]+2 and item.Location[3]==point[3])
        )lua";
        script+=" assert(item.Type=='"+std::string(mode)+"' and item.ArrowColor=='"+color+"' and item.Mesh=='"+mesh+"')";
        Script(s.L,script.c_str());
        std::printf("tick %d ping %s %s %s\n",sim.mTick,mode,color,mesh);
    };
    // The alert and attack BPs share M_ObjectiveArrow and only the
    // material changes. The sim sends each mesh blueprint to the player.
    auto mesh=[&](const char* name) -> const UserFrameReceiver::Record* {
        const auto path=std::string("/meshes/game/ping_")+name;
        auto* bp=sim.mRules->FindMesh(RResId(path.c_str()));
        Require(bp && !bp->mLODs.empty(),"ping mesh blueprint");
        for (const auto& [id,entry]:s.receiver.Entries())
            if (entry.data.mMesh==bp && entry.data.mScmResource) return &entry;
        return nullptr;
    };
    auto point=s.initialFocus;
    point.x+=10;
    point.z-=5;
    const auto cursor=s.Aim(point);
    Require(cursor.valid,"test world pointer");
    const auto pos=cursor.position;
    // Both early returns in the shipped script must leave the lock free
    // for the local player's next command on this same beat.
    Script(s.L,"import('/lua/ui/game/gamemain.lua').supressExitDialog=true");
    key(VK_F7);
    Script(s.L,"import('/lua/ui/game/gamemain.lua').supressExitDialog=nil");
    auto army=s.view.army;
    s.view.army=~0u;
    key(VK_F6);
    s.view.army=army;
    key(VK_F5);
    step();
    Require(pings.Active(),"F5 alert callback missing");
    verify("alert","yellow","alert_marker");
    // The sim script locks all three commands for its first second.
    UserSelection selected;
    auto* engineer=s.receiver.FindUnit({1});
    Require(engineer!=nullptr,"starting engineer");
    selected.try_emplace(engineer,engineer);
    s.orders.Select(selected,true);
    auto toggle=[&] {
        controls.Key(VK_CONTROL,true,0);
        key('K');
        controls.Key(VK_CONTROL,false,0);
    };
    toggle();
    key(VK_F6);
    step();
    Script(s.L,"assert(playerSync.ping[1].Type=='alert')");
    Require(!mesh("move"),"second ping locked");
    auto* first=mesh("alert_marker");
    Require(first && first->object,"alert blueprint and model resource in the player frame");
    const auto scale=first->data.mUnknown0C.x;
    std::printf("alert model %s at %.3f %.3f %.3f visibility %d scale %.3f\n",
                first->data.mMesh->mLODs.front().mMeshName.c_str(),first->object->mPosition.x,
                first->object->mPosition.y,first->object->mPosition.z,int(first->data.mVisibility),scale);
    Require(first->data.mVisibility==VIZMODE_Always &&
            std::abs(first->object->mPosition.x-pos.x)<.001f &&
            std::abs(first->object->mPosition.y-pos.y-2)<.001f &&
            std::abs(first->object->mPosition.z-pos.z)<.001f,"sim mesh above cursor");
    std::puts("sim mesh and shared lock passed");
    CMauiText* label=nullptr;
    for (auto* child:frame.mChildren) {
        if (auto* text=dynamic_cast<CMauiText*>(child);text && child->mRenderPass==labels.pass) label=text;
    }
    Require(label && label->GetText()=="5" && std::abs(label->mAlpha-.9f)<.001f,"shared frame tick");
    toggle();
    step();
    Require(mesh("alert_marker") && mesh("alert_marker")->data.mUnknown0C.x!=scale,"mesh animation");
    Require(label->GetText()=="Cancelled","cancel countdown with pings active");
    std::puts("countdown and tactical overlay tick once");
    pings.DrawControls(recorder);
    Require(recorder.names.empty(),"rings hidden at close range");
    view.controller.SetTargetDistance(view.controller.MaxDistance());
    step(2);
    pings.DrawControls(recorder);
    auto* ring=pings.view->mChildren.at(1);
    auto raised=pos;
    raised.y+=2;
    const auto center=s.camera.Project(raised);
    Require(!ring->IsHidden() && ring->IsHitTestDisabled() && ring->mAlpha>0 && ring->mAlpha<1 &&
            std::abs(ring->mLeft.Get()+.5f*ring->mWidth.Get()-center.x)<.1f &&
            std::abs(ring->mTop.Get()+.5f*ring->mHeight.Get()-center.y)<.1f,
            "ring over the projected ping mesh");
    Require(recorder.Contains("ring_yellow02-blur.dds") && !recorder.Vertices().empty(),"distant yellow ring");
    recorder.Reset();
    s.frameServices.uiHidden=true;
    pings.DrawControls(recorder);
    Require(recorder.Vertices().empty() && recorder.names.empty(),"HUD hidden");
    s.frameServices.uiHidden=false;
    std::puts("yellow ring, visibility and native atlas upload passed");
    auto look=[&](float offset) {
        auto target=s.initialFocus;
        target.x+=offset;
        s.camera.SetLookAt({target.x,target.y+60,target.z},target,{0,0,-1});
    };
    view.Focus(s.initialFocus.x,s.initialFocus.z,55);
    look(150);
    step();
    pings.DrawControls(recorder);
    Require(recorder.Contains("ping_edge_yellow_l_up.dds") && recorder.Contains("ping_edge_yellow_glow.dds"),
            "edge arrow and glow");
    auto* arrow=pings.view->mChildren.front();
    auto location=MAKELPARAM(int(arrow->mLeft.Get()+arrow->mWidth.Get()*.5f),
                             int(arrow->mTop.Get()+arrow->mHeight.Get()*.5f));
    Require(!pings.Pointer({WM_MOUSEMOVE,0,location},false),"HUD in front of indicator");
    auto down=[&] {
        Require(pings.Pointer({WM_MOUSEMOVE,0,location},true) &&
                pings.Pointer({WM_LBUTTONDOWN,MK_LBUTTON,location},true) &&
                pings.Captured() && MauiFrameInput::HasCapture(),"arrow press capture");
    };
    down();
    pings.Cancel();
    Require(!pings.Captured() && !MauiFrameInput::HasCapture() && !MAUI_GetDragger(),"arrow cancel");
    down();
    look(0);
    step();
    Require(!pings.Captured() && !MauiFrameInput::HasCapture() && !MAUI_GetDragger(),"hidden arrow cancels");
    look(150);
    step();
    // RestoreSettings follows a ray from the raised marker down to the
    // terrain. At an oblique camera angle its focus need not equal pos.
    const float limit=std::numeric_limits<float>::infinity();
    const auto ray=draw::Direction(view.controller.Yaw(),view.controller.Pitch());
    const auto expected=s.sim.mMap->TraceSurface({raised,ray,-limit,limit});
    const auto range=view.controller.Distance();
    down();
    Require(pings.Pointer({WM_LBUTTONUP,0,location},true) && !pings.Captured() &&
            !MauiFrameInput::HasCapture() && !MAUI_GetDragger(),"arrow click");
    const auto restored=view.controller.Focus();
    std::printf("indicator terrain focus %.3f %.3f %.3f\n",restored.x,restored.y,restored.z);
    Require(std::abs(restored.x-expected.x)<.01f && std::abs(restored.y-expected.y)<.01f &&
            std::abs(restored.z-expected.z)<.01f && view.controller.Distance()==range,
            "terrain-aligned indicator camera focus");
    look(0);
    step();
    std::puts("edge arrow and glow, cancel and click passed");
    view.controller.SetTargetDistance(view.controller.MaxDistance());
    step(4);
    auto next=[&](int k,const char* mode,const char* color,const char* needle) {
        key(k);
        step(3);
        verify(mode,color,needle);
        recorder.Reset();
        pings.DrawControls(recorder);
        Require(recorder.Contains(std::string("ring_")+color+"02-blur.dds"),"colored ring");
        Require(mesh(needle),"animated world mesh");
    };
    next(VK_F6,"move","blue","move");
    step(10);
    next(VK_F7,"attack","red","attack_marker");
    std::puts("move and attack meshes and rings passed");
    while (sim.mTick<145) step();
    Require(!pings.Active() && !labels.Active() && !mesh("alert_marker") &&
            !mesh("move") && !mesh("attack_marker"),"ping lifetime ends");
    Require(s.receiver.FindUnit({1}) && !s.receiver.FindUnit({1})->mDead,"cancelled engineer survives");
    frame.Collect();
    Require(!recorder.firstRing.expired(),"atlas retains texture after ring destruction");
    recorder.atlas.Clear();
    Require(recorder.firstRing.expired(),"atlas released the old owner");
    std::puts("atlas ownership after controls expire passed");
    std::puts("all transient controls and ping meshes cleared");
    s.frameServices.cameras=nullptr;
    std::puts("stockping passed");
}
} // namespace stockping

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        return stockskirmish::Run(false,stockping::Play,argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock ping failed at %s\n",e.what());
        return 1;
    }
}
