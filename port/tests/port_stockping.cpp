#include "stock_ping.h"
#include "stock_cursor.h"
#include "stock_replay_controls.h"
#include "stock_replay_keys.h"
#include "../src/moho/UserMeshSight.h"
#include <filesystem>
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
    std::shared_ptr<ID3DTextureSheet> LoadCachedTexture(const char* name,ResourceWatcher* watch,bool fallback) override {
        return LoadTexture(name,watch,fallback);
    }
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

static void CheckReplayMapping(stockplay::PlayerControls<Host,View>& controls) {
    auto& s=controls.s;
    auto& keys=UIKeyMap::Get();
    using stockreplay::BlocksObserverAction;
    Require(BlocksObserverAction('K',false,true,false),"replay Ctrl-K blocked");
    Script(s.L,R"lua(
        local mapper=import('/lua/keymap/keymapper.lua')
        mapper.SetUserKeyMapping('Shift-F9','Ctrl-K','suicide')
        mapper.SetUserKeyMapping('Ctrl-K','F7','ping_attack')
    )lua");
    keys.Clear();
    keys.Load(s.L);
    Require(BlocksObserverAction(VK_F9,true,false,false) && !BlocksObserverAction('K',false,true,false),
            "replay destruction action follows remapping");
    controls.Key(VK_CONTROL,true,0);
    controls.Key('K',true,0);
    controls.Key('K',false,0);
    controls.Key(VK_CONTROL,false,0);
    Script(s.L,R"lua(
        import('/lua/ui/game/ping.lua').UpdateMarker({Action='renew'})
        assert(playerSync.liveCallbacks==0)
        import('/lua/keymap/keymapper.lua').ClearUserKeyMap()
    )lua");
    keys.Clear();
    keys.Load(s.L);
    Require(BlocksObserverAction('K',false,true,false),"restored Ctrl-K");
}

template<class Step>
void CheckMarkers(stockworld::Session& s,stockreplay::Controller* viewer,stockplay::PlayerPings& pings,
                  stockplay::PlayerUnitText& labels,stockplay::PlayerControls<Host,View>& controls,
                  Step&& step,bool limit) {
    auto focus=[&](int army) {
        if (viewer) Require(viewer->Focus(army),"marker focus");
        step(5);
        Require(s.receiver.FocusArmy()==unsigned(viewer?army:0) && s.db.mSource==(viewer?255u:0u),
                "named marker identity");
    };
    focus(0);
    Script(s.L,R"lua(
        local mapper=import('/lua/keymap/keymapper.lua')
        for _,action in mapper.GetCurrentKeyMap() do assert(action~='ping_marker') end
        mapper.SetUserKeyMapping('Shift-F9','','ping_marker')
    )lua");
    auto reload=[&] { auto& map=UIKeyMap::Get();map.Clear();map.Load(s.L); };
    reload();
    auto dispatch=[&](UINT type,unsigned code) {
        if (pings.Key({type,code,0},controls.keys)) return true;
        if (type==WM_KEYDOWN || type==WM_KEYUP) controls.Key(code,type==WM_KEYDOWN,0);
        return false;
    };
    auto open=[&] {
        dispatch(WM_KEYDOWN,VK_SHIFT);
        dispatch(WM_KEYDOWN,VK_F9);
        dispatch(WM_KEYUP,VK_F9);
        dispatch(WM_KEYUP,VK_SHIFT);
        pings.Advance(labels,.016f);
        return dynamic_cast<CMauiEdit*>(MAUI_KeyboardFocus());
    };
    if (limit) {
        Require(!viewer,"fresh marker limit fixture");
        for (int i=1;i<=15;++i) {
            Require(open(),"marker capacity edit");
            for (char c:"M"+std::to_string(i)) Require(dispatch(WM_CHAR,c),"marker name");
            Require(dispatch(WM_CHAR,VK_RETURN),"submit marker");
            step(14);
        }
        Script(s.L,R"lua(
            assert(import('/lua/ui/game/ping.lua').MaxMarkers==15)
            local markers=playerPings.Markers[0]
            assert(table.getsize(markers)==15 and markers[15].data.Name=='M15')
            assert(playerSync.liveCallbacks==15)
        )lua");
        for (int key:{VK_RETURN,VK_ESCAPE,0}) {
            Require(!open() && pings.Warning() && !MAUI_KeyboardFocus(),"full marker warning");
            auto* dialog=MAUI_InputCaptures().Current();
            Require(dialog && dialog->GetName()=="quickDialogGroup" &&
                    dialog->mRenderPass==pings.pass,"stock warning parent and pass");
            Script(s.L,R"lua(
                local dialog=GetInputCapture()
                assert(dialog:GetParent()==playerPings and dialog._button1)
                assert(dialog._background.Width()>80)
            )lua");
            Require(dispatch(WM_CHAR,VK_RETURN) && pings.Warning(),"warning requires KeyDown");
            Require(dispatch(WM_KEYDOWN,VK_F5) && pings.Warning(),"blocked world key");
            dispatch(WM_KEYUP,VK_F5);
            auto corner=MAKELPARAM(1,1);
            Require(pings.Pointer({WM_MOUSEMOVE,0,corner},true) &&
                    pings.Pointer({WM_RBUTTONDOWN,MK_RBUTTON,corner},true) &&
                    pings.Pointer({WM_RBUTTONUP,0,corner},true) && pings.Warning(),"block map clicks");
            if (key) {
                Require(dispatch(WM_KEYDOWN,key),"warning dismissal key");
                dispatch(WM_KEYUP,key);
            } else {
                pings.frame->Invalidate();
                pings.frame->RebuildDrawOrder();
                dialog->Table().PushArgument(s.L);
                lua_getfield(s.L,-1,"_button1");
                auto* button=dynamic_cast<CMauiControl*>(CScriptObject::Find(s.L,-1));
                lua_pop(s.L,2);
                Require(button && pings.Owns(button),"warning button");
                auto xy=MAKELPARAM(int(std::lround(button->mLeft.Get()+button->mWidth.Get()*.5f)),
                                   int(std::lround(button->mTop.Get()+button->mHeight.Get()*.5f)));
                Require(pings.Pointer({WM_MOUSEMOVE,0,xy},true) &&
                        pings.Pointer({WM_LBUTTONDOWN,MK_LBUTTON,xy},true) && pings.Captured() &&
                        pings.Pointer({WM_LBUTTONUP,0,xy},true) && !pings.Captured(),"warning OK button");
            }
            step(1);
            Require(!MAUI_InputCaptures().Any() && !MAUI_KeyboardFocus(),"dismissed marker warning");
            Script(s.L,"assert(playerSync.liveCallbacks==15 and table.getsize(playerPings.Markers[0])==15)");
        }
        Script(s.L,"import('/lua/ui/game/ping.lua').UpdateMarker({Owner=0,ID=7,Action='delete'})");
        step(2);
        Script(s.L,"assert(table.getsize(playerPings.Markers[0])==14 and not playerPings.Markers[0][7])");
        Require(open() && dispatch(WM_CHAR,'R') && dispatch(WM_CHAR,VK_RETURN),"reuse marker slot");
        step(2);
        Script(s.L,R"lua(
            local markers=playerPings.Markers[0]
            assert(table.getsize(markers)==15 and markers[7].data.Name=='R' and playerSync.liveCallbacks==17)
            import('/lua/keymap/keymapper.lua').ClearUserKeyMap()
        )lua");
        reload();
        std::puts("15 marker limit, modal input, Enter, Escape, OK and slot reuse passed");
        return;
    }
    auto* edit=open();
    if (viewer) Require(!edit && !pings.Active(),"no observer marker dialog");
    else {
        Require(edit && pings.Owns(edit) && edit->mMaxChars==30,"marker name edit");
        // Use the original Cancel button without assuming a particular skin size.
        auto* dialog=edit->mParent;
        auto it=std::find_if(dialog->mChildren.begin(),dialog->mChildren.end(),[](auto* item) {
            return item->GetName()=="button";
        });
        Require(it!=dialog->mChildren.end(),"marker cancel button");
        auto* button=*it;
        pings.frame->Invalidate();
        pings.frame->RebuildDrawOrder();
        auto xy=MAKELPARAM(int(std::lround(button->mLeft.Get()+button->mWidth.Get()*.5f)),
                           int(std::lround(button->mTop.Get()+button->mHeight.Get()*.5f)));
        Require(pings.Pointer({WM_MOUSEMOVE,0,xy},true) &&
                pings.Pointer({WM_LBUTTONDOWN,MK_LBUTTON,xy},true) && pings.Captured() &&
                pings.Pointer({WM_LBUTTONUP,0,xy},true) && !pings.Captured(),"cancel marker name");
        pings.Advance(labels,.016f);
        Require(!pings.Active() && !MAUI_KeyboardFocus(),"cancel cleared marker dialog");
        Script(s.L,"assert(playerSync.liveCallbacks==0)");
        edit=open();
        Require(edit && pings.Owns(edit),"reopened marker name");
        auto nav=[&](unsigned key) {
            Require(dispatch(WM_KEYDOWN,key),"marker edit key");
            dispatch(WM_KEYUP,key);
        };
        auto type=[&](const char* word) {
            for (;*word;++word) Require(dispatch(WM_CHAR,*word),"marker character");
        };
        type("XBridge");
        nav(VK_HOME);
        nav(VK_DELETE);
        nav(VK_END);
        type("!\b");
        dispatch(WM_KEYDOWN,VK_CONTROL);
        nav('K');
        dispatch(WM_KEYUP,VK_CONTROL);
        Require(edit->GetText()=="Bridge","marker text editing");
        nav(VK_RETURN);
        Require(dispatch(WM_CHAR,VK_RETURN),"confirm marker name");
        pings.Advance(labels,.016f);
        Require(!dynamic_cast<CMauiEdit*>(MAUI_KeyboardFocus()),"marker released focus");
    }
    Script(s.L,"import('/lua/keymap/keymapper.lua').ClearUserKeyMap()");
    reload();
    Script(s.L,R"lua(
        function markerState(action,name,orders,renew,moved)
            assert(playerSync.samples==1,'marker cue')
            local m=playerSync.ping and playerSync.ping[1]
            if action then
                assert(m and (m.Action or m.Type)==action,'marker message')
                assert((not not m.Renew)==renew,'marker renewal')
            end
            playerSync.ping=nil
            local group=playerPings.Markers[0] and playerPings.Markers[0][1]
            if not name then assert(not group,'stale marker') return end
            assert(group and group.Name:GetText()==name and group.data.Name==name,'marker title')
            assert(group.Name:GetParent()==group and group.Name:GetRenderPass()==playerPings:GetRenderPass(),
                   'label parent and pass')
            assert(group.data.Owner==0 and group.data.Color==GetArmiesTable().armiesTable[1].color,
                   'original marker owner')
            assert(group:IsHidden()~=orders and not group.Marker:IsHidden(),'order label visibility')
            if SessionIsReplay() then assert(group.Marker:IsHitTestDisabled(),'observer marker editing') end
            if not markerX then markerX=group.data.Location[1] end
            if moved then
                for i=1,3 do
                    assert(math.abs(group.data.Location[i]-markerTarget[i])<.001,'unprojected coordinate')
                end
            else assert(group.data.Location[1]==markerX,'original marker coordinate') end
        end
    )lua");
    step(2);
    Script(s.L,"markerState('marker','Bridge',false,false,false)");
    s.input.CommandGraph();
    Script(s.L,"markerState(nil,'Bridge',true,false,false)");
    s.input.CloseGraph();
    Script(s.L,"markerState(nil,'Bridge',false,false,false)");
    s.input.CommandGraph();
    step(100); // The ring and camera arrow have expired. The marker stays.
    Script(s.L,R"lua(
        markerState(nil,'Bridge',true,false,false)
        import('/lua/ui/game/ping.lua').UpdateMarker({ID=1,Owner=0,Action='rename',Name='Ridge'})
    )lua");
    step(2);
    Script(s.L,"markerState('rename','Ridge',true,false,false)");
    focus(1);
    if (viewer) {
        Script(s.L,"markerState('flush',nil,false,false,false)");
        Require(!pings.Active(),"enemy marker cleanup");
    }
    focus(2);
    if (viewer) Script(s.L,"markerState('marker','Ridge',true,true,false)");
    auto markerPoint=[&] {
        Script(s.L,"targetMarker=playerPings.Markers[0][1].Marker");
        lua_getglobal(s.L,"targetMarker");
        auto* icon=dynamic_cast<CMauiControl*>(CScriptObject::Find(s.L,-1));
        lua_pop(s.L,1);
        Require(icon && pings.Owns(icon),"stock marker icon");
        pings.frame->Invalidate();
        pings.frame->RebuildDrawOrder();
        return MAKELPARAM(int(icon->mLeft.Get()+icon->mWidth.Get()*.5f),
                          int(icon->mTop.Get()+icon->mHeight.Get()*.5f));
    };
    auto send=[&](UINT type,WPARAM state,LPARAM point) {
        Require(pings.Pointer({type,state,point},true),"marker pointer");
    };
    constexpr int dx=700,dy=360;
    const auto expected=controls.v.controller.ScreenToWorld({float(dx),float(dy)},true);
    SCR_VectorObject(s.L,expected).PushArgument(s.L);
    lua_setglobal(s.L,"markerTarget");
    if (viewer) {
        Script(s.L,R"lua(
            import('/lua/ui/game/ping.lua').UpdateMarker({
                ID=1,Owner=0,Action='move',Location={1,2,3}})
        )lua");
        step();
    } else {
        auto point=markerPoint();
        send(WM_MOUSEMOVE,MK_SHIFT,point);
        send(WM_LBUTTONDOWN,MK_SHIFT|MK_LBUTTON,point);
        step();
        Require(pings.Captured(),"marker press retained across frame");
        send(WM_MOUSEMOVE,MK_SHIFT|MK_LBUTTON,MAKELPARAM(dx,dy));
        send(WM_LBUTTONUP,MK_SHIFT,MAKELPARAM(dx,dy));
        Require(!pings.Captured() && !MAUI_GetDragger(),"marker release");
    }
    step(13);
    Script(s.L,"markerState('move','Ridge',true,false,true)");
    focus(-1);
    if (viewer) {
        Script(s.L,"markerState('flush',nil,false,false,false)");
        Require(!pings.Active(),"unfocused marker cleanup");
    }
    focus(0);
    if (viewer) Script(s.L,"markerState('marker','Ridge',true,true,true)");
    if (viewer) Script(s.L,"import('/lua/ui/game/ping.lua').UpdateMarker({ID=1,Owner=0,Action='delete'})");
    else {
        auto point=markerPoint();
        send(WM_MOUSEMOVE,MK_SHIFT|MK_CONTROL,point);
        send(WM_RBUTTONDOWN,MK_SHIFT|MK_CONTROL|MK_RBUTTON,point);
        send(WM_RBUTTONUP,MK_SHIFT|MK_CONTROL,point);
    }
    step(2);
    Script(s.L,"markerState('delete',nil,false,false,false)");
    s.input.CloseGraph();
    step(7);
    Require(!pings.Active() && !pings.Captured(),"marker deletion");
    if (viewer) {
        Require(viewer->Finished() && s.db.mSource==255,"marker EOF");
        Script(s.L,"assert(playerSync.liveCallbacks==0)");
    } else Script(s.L,"assert(playerSync.liveCallbacks==4)");
    std::printf("%s named marker create, rename, move, delete and graph visibility passed\n",
                viewer?"watch":"record");
}

void Exercise(Sim& sim,freshproduction::LocalClient& client,bool recorded,stockreplay::Playback* replay,
              bool markers=false) {
    stockworld::Session s(sim,client);
    std::unique_ptr<UIFocusBindings> focus;
    std::unique_ptr<stockreplay::Controller> viewer;
    if (replay) viewer=std::make_unique<stockreplay::Controller>(s,*replay);
    else focus=std::make_unique<UIFocusBindings>(s.groups,s.orders);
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
    MauiCursorHost cursorHost(assets);
    std::unique_ptr<MauiCursorLua> uiCursor;
    if (markers) {
        uiCursor=std::make_unique<MauiCursorLua>(s.L,cursorHost);
        pointer.decals=std::make_unique<ScriptedDecalLua>(s.L,[&](draw::Point2 p){
            return s.sim.mMap->TraceHeightField(s.camera.ScreenRay(p));
        });
        Script(s.L,stockcursor::setup);
        Script(s.L,"SetCursor(import('/lua/ui/uiutil.lua').CreateCursor()) GetCursor():UseQuadCursor(true)");
        Require(uiCursor->Current() && uiCursor->Current()->mTexture,"world cursor ready");
    }
    ui::GameHud hud(assets);
    if (!hud.Load(s.L,terrainframe::width,terrainframe::height,!replay)) throw std::runtime_error(hud.Error());
    if (viewer) {
        Require(viewer->hud.Initialize(hud.Painter(),s.L,terrainframe::width,terrainframe::height),
                "replay control bar");
        viewer->Refresh();
    }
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
        if (!viewer || !stockreplay::BlocksObserverAction(code,controls.keys[VK_SHIFT],
                                                          controls.keys[VK_CONTROL],controls.keys[VK_MENU]))
            controls.Key(code,true,0);
        controls.Key(code,false,0);
        Require(!lua_gettop(s.L),"ping key stack");
    };
    auto step=[&](unsigned beats=1) {
        for (unsigned i=0;i<beats;++i) {
            auto before=sim.mTick;
            if (viewer) viewer->Update(.1);
            else client.Advance();
            Require(sim.mTick==before+1,"ping tick");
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
    if (recorded || markers) {
        Script(s.L,R"lua(
            local issue=SimCallback
            playerSync.liveCallbacks=0
            playerSync.samples=0
            playerSync.pingCue='snd_UI_PC_Frontend_Select'
            function SimCallback(...)
                playerSync.liveCallbacks=playerSync.liveCallbacks+1
                return issue(...)
            end
            local sound=PlaySound
            function PlaySound(event,...)
                if type(event)=='string' and string.find(event,playerSync.pingCue,1,true) then
                    playerSync.samples=playerSync.samples+1
                end
                return sound(event,...)
            end
        )lua");
        if (markers) {
            Script(s.L,"playerSync.pingCue='UI_Main_IG_Click'");
            CheckMarkers(s,viewer.get(),pings,labels,controls,step,!recorded);
            s.frameServices.cameras=nullptr;
            return;
        }
        if (viewer) CheckReplayMapping(controls);
        struct Event {
            unsigned key;
            int focus;
            const char* name;
            const char* model;
            const char* color;
        };
        const Event events[]={
            {VK_F5, 0,"alert","alert_marker","yellow"},
            {VK_F6, 2,"move","move","blue"},
            {VK_F7, 1,"attack","attack_marker","red"},
            {VK_F5,-1,"alert","alert_marker","yellow"},
            {VK_F7, 0,"attack","attack_marker","red"},
        };
        for (const auto& ping:events) {
            unsigned until=client.beat+125;
            if (viewer) Require(viewer->Focus(ping.focus),"choose replay army");
            step(5);
            int current=viewer?ping.focus:0;
            Require(s.receiver.FocusArmy()==unsigned(current) && s.db.mSource==(viewer?255u:0u),
                    "ping observer identity");
            // The owner and ally receive the overlay. The free observer
            // can see the world mesh without receiving Sync.Ping.
            const bool receive=current==0 || current==2;
            const bool visible=current!=1;
            Script(s.L,"playerSync.ping=nil playerSync.samples=0");
            key(ping.key);
            step();
            const auto* model=mesh(ping.model);
            Require(bool(model)==visible && (!model || model->data.mVisibility==VIZMODE_Always),
                    "ping model visibility");
            if (receive) {
                // Owner is always the recorded sender, including for an ally.
                auto check=std::string("local p=assert(playerSync.ping[1]) ")+
                    "assert(p.Owner==0 and p.Type=='"+ping.name+"' and playerSync.samples==1)";
                Script(s.L,check.c_str());
            } else Script(s.L,"assert(not playerSync.ping and playerSync.samples==0)");
            Require(pings.Active()==receive,"allied ping controls");
            if (&ping==events) {
                UserSelection selected;
                auto* engineer=s.receiver.FindUnit({1});
                Require(engineer && !engineer->mDead,"recorded engineer");
                selected.try_emplace(engineer,engineer);
                s.orders.Select(selected,true);
                auto destroy=[&] {
                    controls.Key(VK_CONTROL,true,0);
                    key('K');
                    controls.Key(VK_CONTROL,false,0);
                    step();
                };
                destroy();
                CMauiText* label=nullptr;
                for (auto* child:frame.mChildren)
                    if (child->mRenderPass==labels.pass) label=dynamic_cast<CMauiText*>(child);
                Require(label && label->GetText()=="5" && std::abs(label->mAlpha-.9f)<.001f,
                        "one countdown tick with active ping");
                destroy();
                Require(label->GetText()=="Cancelled","recorded Ctrl-K cancellation");
            } else step(2);
            view.controller.SetTargetDistance(view.controller.MaxDistance());
            step(2);
            recorder.Reset();
            pings.DrawControls(recorder);
            Require(recorder.Contains(std::string("ring_")+ping.color+"02-blur.dds")==receive,
                    "replay ring texture");
            std::printf("%s ping %s tick %d focus %d model %d overlay %d\n",viewer?"watch":"record",
                        ping.name,sim.mTick,current,int(bool(model)),int(receive));
            if (viewer && &ping==events) {
                // The supplied arrow callback changes only the local camera.
                view.Focus(s.initialFocus.x,s.initialFocus.z,55);
                auto look=[&](float dx) {
                    auto center=s.initialFocus;
                    center.x+=dx;
                    s.camera.SetLookAt({center.x,center.y+60,center.z},center,{0,0,-1});
                };
                look(150);
                step();
                recorder.Reset();
                pings.DrawControls(recorder);
                Require(recorder.Contains("ping_edge_yellow_l_up.dds"),"replay camera indicator");
                auto* arrow=pings.view->mChildren.front();
                auto location=MAKELPARAM(int(arrow->mLeft.Get()+arrow->mWidth.Get()*.5f),
                                         int(arrow->mTop.Get()+arrow->mHeight.Get()*.5f));
                auto previous=view.controller.Focus();
                auto press=[&] {
                    Require(pings.Pointer({WM_MOUSEMOVE,0,location},true) &&
                            pings.Pointer({WM_LBUTTONDOWN,MK_LBUTTON,location},true) && pings.Captured(),
                            "observer arrow capture");
                };
                auto* pause=viewer->hud.Find("b_pause");
                Require(pause && pause->visible,"replay pause control");
                const auto box=pause->rect;
                int x=(box.x0+box.x1)/2,y=(box.y0+box.y1)/2;
                press();
                Require(viewer->hud.Pick(x,y)==pause &&
                        pings.Pointer({WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x,y)},true) &&
                        pings.Pointer({WM_LBUTTONUP,0,MAKELPARAM(x,y)},true) && !pings.Captured() &&
                        !MauiFrameInput::HasCapture() && !MAUI_GetDragger() &&
                        view.controller.Focus().x==previous.x,"release over replay bar");
                press();
                Require(pings.Pointer({WM_LBUTTONUP,0,location},true) && !pings.Captured() &&
                        std::abs(view.controller.Focus().x-previous.x)>1.f,"observer arrow camera click");
                look(0);
            }
            if (viewer) Script(s.L,"assert(playerSync.liveCallbacks==0)");
            Require(client.beat<until,"event timeline");
            step(until-client.beat);
            Require(!pings.Active() && !labels.Active() && !mesh(ping.model),"ping retirement");
        }
        if (viewer) {
            Require(viewer->Finished() && s.db.mSource==255 && client.AtReplayEnd(),"ping replay EOF");
            Script(s.L,"assert(playerSync.liveCallbacks==0)");
        } else Script(s.L,"assert(playerSync.liveCallbacks==7)");
        s.frameServices.cameras=nullptr;
        return;
    }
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

void Play(Sim& sim,freshproduction::LocalClient& client) {
    Exercise(sim,client,false,nullptr);
}

int Replay(const char* data,bool markers) {
    namespace fs=std::filesystem;
    const char* path=markers?"Markers.SC2Replay":"Pings.SC2Replay";
    Require(fs::is_directory("profile") && fs::is_regular_file("Taken.SC2Replay") &&
            !fs::exists(path),"run check_stockreplaypings.py");
    stockskirmish::Match match;
    match.sides.push_back({"ARMY_3",3,1,6,"Normal"});
    stockreplay::Recorder record;
    auto play=[&](Sim& sim,freshproduction::LocalClient& client) {
        Require(record.Start(path,client),"record pings");
        Exercise(sim,client,true,nullptr,markers);
        Require(record.Finish(),"complete ping recording");
    };
    auto capture=[&](LaunchInfoNew& launch) { Require(record.Capture(launch),"ping setup"); };
    Require(!stockskirmish::Run(true,play,data,nullptr,nullptr,false,&match,capture),"ping recording");
    LocalReplay stream;
    Require(stream.Open(path) && stream.beats==(markers?162u:635u) && stream.commands==(markers?4u:7u),
            "recorded ping commands");
    auto view=[markers](Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& playback) {
        Exercise(sim,client,true,&playback,markers);
    };
    return stockreplay::Run(stream,view,data);
}
} // namespace stockping

int main(int argc,char** argv) {
    const bool markers=argc==3 && std::string(argv[2])=="--markers";
    const bool limit=argc==3 && std::string(argv[2])=="--limit";
    if (argc!=2 && !markers && !limit && (argc!=3 || std::string(argv[2])!="--replay")) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        if (limit) return stockskirmish::Run(false,[](Moho::Sim& sim,freshproduction::LocalClient& client) {
            stockping::Exercise(sim,client,false,nullptr,true);
        },argv[1]);
        if (argc==3) return stockping::Replay(argv[1],markers);
        return stockskirmish::Run(false,stockping::Play,argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock ping failed at %s\n",e.what());
        return 1;
    }
}
