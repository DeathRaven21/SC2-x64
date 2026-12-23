#include "stock_unit_text.h"
#include "stock_objective.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/UIDialogLua.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/UserPanel.h"
#include <cmath>

namespace stockunittext {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
struct Recorder final : PrimitiveBatch,IGlyphRenderer {
    std::vector<TextureVertex> draws;
    void Submit() override { throw std::runtime_error("unexpected graphics submission"); }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& glyph) override {
        Require(bool(glyph),"software glyph");
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex&,const TextureVertex&,const TextureVertex&) override {
        draws.push_back(a);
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
    s.Prepare("",{},nullptr,[&](lua_State* L) { layers.InitializeSkirmish(L); });
    Host host;
    View view{*s.sim.mMap};
    view.Focus(s.initialFocus.x,s.initialFocus.z,55);
    stockplay::PlayerControls<Host,View> controls{host,s,view};
    controls.BindKeys();
    s.frameServices.cameras=&CameraList::Get();
    UserPanel units(s.L,s.orders);
    stockobjective::Assets assets;
    ui::GameHud hud(assets);
    if (!hud.Load(s.L,terrainframe::width,terrainframe::height,true)) throw std::runtime_error(hud.Error());
    auto& dialog=hud.PauseDialog();
    UIDialogLua alerts{dialog,{},{},{}};
    alerts.Register(s.L);
    Script(s.L,"assert(not playerUnitText and not pcall(import,'/lua/ui/game/confirmunitdestroy.lua'))");
    stockplay::PlayerUnitText text{s};
    auto& frame=*layers.frame;
    text.Bind(frame,false);
    auto select=[&](std::initializer_list<unsigned> ids) {
        UserSelection selected;
        for (unsigned id:ids) {
            auto* unit=s.receiver.FindUnit({id});
            Require(unit && !unit->mDead,"opening unit alive");
            selected.try_emplace(unit,unit);
        }
        s.orders.Select(selected,true);
    };
    auto press=[&] {
        controls.Key(VK_CONTROL,true,0);
        controls.Key('K',true,0);
        controls.Key('K',true,1u<<30);
        controls.Key('K',false,0);
        controls.Key(VK_CONTROL,false,0);
        Require(!lua_gettop(s.L),"Ctrl-K stack");
    };
    auto step=[&] {
        client.Advance();
        units.AttachUnits();
        if (text.campaign) frame.OnFrame(.1f);
        text.Advance(.1f);
        if (lua_gettop(s.L)) {
            if (auto* e=lua_tostring(s.L,-1)) throw std::runtime_error(e);
            throw std::runtime_error("Unbalanced player stack");
        }
    };
    auto labels=[&] {
        std::vector<CMauiText*> result;
        for (auto* item:frame.mChildren) if (item->mRenderPass==text.pass)
            if (auto* label=dynamic_cast<CMauiText*>(item)) result.push_back(label);
        return result;
    };
    Require(!text.Active() && !dialog.IsOpen(),"no initial countdown");
    select({});
    press();
    Require(!text.Active() && !dialog.IsOpen(),"empty skirmish selection");
    select({1});
    press();
    for (int i=0;i<8 && !text.Active();++i) step();
    Require(text.Active() && labels().size()==1,"Ctrl-K did not start the stock countdown");
    std::printf("countdown tick %d text %s alpha %.2f\n",sim.mTick,labels().front()->GetText().c_str(),
                labels().front()->mAlpha);
    auto* label=labels().front();
    Require(label->GetText()=="5" && label->mDropShadow && label->IsHitTestDisabled() &&
            label->mFont && label->mAlpha>0 && label->mAlpha<1,"countdown text and style");
    auto pos=s.camera.Project(s.receiver.FindUnit({1})->mPosition);
    Require(std::abs(label->mLeft.Get()+.5f*label->mWidth.Get()-pos.x)<.01f &&
            std::abs(label->mTop.Get()+50.f-pos.y)<.01f,"projected countdown position");
    Recorder recorder;
    s.frameServices.uiHidden=true;
    text.DrawControls(recorder);
    Require(recorder.draws.empty(),"hidden HUD suppresses countdown");
    s.frameServices.uiHidden=false;
    text.DrawControls(recorder);
    const auto& quads=recorder.draws;
    Require(quads.size()==2 && (quads[0].color&0xffffff)==0 && (quads[1].color&0xffffff)==0xffffff &&
            quads[0].position.x-quads[1].position.x==1.f && quads[0].position.y-quads[1].position.y==1.f,
            "one shadow and one foreground glyph");
    std::puts("projected text, shadow and hidden HUD passed");
    for(int i=0;i<12;++i) step();
    Require(label->GetText()=="4","countdown tick");
    press();
    for(int i=0;i<5 && label->GetText()=="4";++i) step();
    Require(label->GetText()=="Cancelled","countdown cancellation label");
    for(int i=0;i<12;++i) step();
    Require(!text.Active(),"cancelled text fades");
    Script(sim.mLua,"assert(GetEntityById(1) and not GetEntityById(1).SelfDestructThread)");
    std::puts("Ctrl-K cancellation preserved the engineer");

    // Publish the same campaign mode flag as a mission. The existing
    // campaign frame loop takes over advancement of MAUI here.
    Script(s.L,R"lua(
        local simSync=setmetatable({},{__index=_G})
        doscript('/lua/SimSync.lua',simSync)
        function PublishToHUD(name,value)
            local before=Sync
            simSync.ResetSyncTable()
            Sync=simSync.Sync
            Sync[name]=value
            OnSync()
            Sync=before
        end
        PublishToHUD('CampaignMode',true)
        assert(import('/lua/ui/campaign/campaignmanager.lua').campaignMode)
        activeLookup=GetUnitById
    )lua");
    text.Bind(frame,true);
    Script(s.L,"assert(activeLookup==GetUnitById)");
    select({0,1});
    press();
    Require(dialog.IsOpen(),"campaign commander restriction");
    auto* message=dialog.Current()->Find("t_dialog");
    Require(message && message->style.text.find("operation")!=std::string::npos,"campaign dialog text");
    dialog.Press(0);
    for(int i=0;i<5;++i) step();
    Require(!dialog.IsOpen() && !text.Active(),"protected selection does not schedule a countdown");
    std::puts("campaign commander protected in a mixed selection");
    select({1,2});
    const int command=sim.mTick;
    press();
    for(int i=0;i<8 && !text.Active();++i) step();
    Require(labels().size()==2 && !dialog.IsOpen(),"two engineer countdowns");
    Require(std::abs(labels().front()->mAlpha-.9f)<.001f,"campaign advances the frame exactly once");
    int start=sim.mTick,death[2]{};
    for (int i=0;i<56;++i) {
        step();
        for (unsigned id:{1u,2u}) {
            auto* entity=sim.mEntities->Find(EntId{id});
            if (!death[id-1] && (!entity || entity->AsUnit()->IsDead())) death[id-1]=sim.mTick;
        }
    }
    std::printf("sim command %d first label %d deaths %d %d\n",command,start,death[0],death[1]);
    Require(start==command+1 && death[0]==command+50 && death[1]==death[0],
            "simultaneous five second deaths");
    Script(sim.mLua,R"lua(
        for _,id in {1,2} do
            local unit=GetEntityById(id)
            assert(not unit or unit:IsDead())
        end
        assert(GetEntityById(0) and not GetEntityById(0):IsDead())
    )lua");
    Require(!text.Active(),"finished countdown cleared");
    std::printf("engineers countdown %d to %d cleared\n",start,sim.mTick);
    Script(s.L,"PublishToHUD('FloatingEntityText',{{entity=0,text='Ready'}})");
    Require(labels().size()==1 && labels().front()->GetText()=="Ready","floating unit text");
    for (int i=0;i<15;++i) frame.OnFrame(.1f);
    Require(!text.Active() && !lua_gettop(s.L),"floating text fades");
    std::puts("floating unit text shares the same pass");
    s.frameServices.cameras=nullptr;
    std::puts("stockunittext passed");
}
} // namespace stockunittext

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        return stockskirmish::Run(false,stockunittext::Play,argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock unit text failed at %s\n",e.what());
        return 1;
    }
}
