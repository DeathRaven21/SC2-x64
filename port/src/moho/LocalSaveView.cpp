#include "LocalSaveView.h"
#include "DiskBdf.h"
#include "UIDialog.h"
#include "UISceneConsole.h"
#include "UIScenePath.h"
#include "UISceneScrollBar.h"
#include "VirtualFileSystem.h"
#include <stdexcept>

namespace Moho::ui {
struct LocalSaveView::Data {
    BasicBDFLoadInterface bdf;
    SceneDisplay display;
    SceneRuntime runtime{bdf,display};
    ScenePainter& painter;
    lua_State* lua;
    std::unique_ptr<LocalSaveMenus> files;
    Element *hover=nullptr,*pressed=nullptr;
    int button=0;

    Data(lua_State* state,SessionLaunchQueue& queue,ID3DDeviceResources& device,
         ScenePainter& draw,int width,int height):painter(draw),lua(state) {
        runtime.host.width=width;
        runtime.host.height=height;
        runtime.host.device=&device;
        runtime.host.resolve=[](const char* name) {
            auto path=ScenePath(name);
            return DISK_GetFileSystem()->Resolve(path.c_str());
        };
        // Keep the scene's PlaySound action connected to the active mixer.
        runtime.builtins.execute=[](const char*) {};
        SceneScriptHost scripts;
        scripts.state=state;
        runtime.Initialize(scripts);
        files=std::make_unique<LocalSaveMenus>(runtime,state,queue);
    }

    Scene* Current() const {
        if (files->Dialog().IsOpen()) return files->Dialog().Current();
        return files->Visible()?files->Current():nullptr;
    }
    void Send(Element* item,const MauiEvent& event) {
        if (!item) return;
        const bool wasOpen=files->Dialog().IsOpen();
        files->Dispatch(*item,event);
        // A prompt takes keyboard focus. Dismissing it leaves the saved
        // text intact until the user clicks in the field or reopens Save.
        if (!wasOpen && files->Dialog().IsOpen()) runtime.edits.Release();
    }
    void Reset() {
        if (hover && hover->kind==Kind::Button) {
            MauiEvent exit;
            exit.type=MET_MouseExit;
            runtime.ticks.Dispatch(*hover,exit);
        }
        if (pressed) pressed->buttonPressed=false;
        hover=pressed=nullptr;
        button=0;
        runtime.host.capture=nullptr;
    }
};

LocalSaveView::LocalSaveView()=default;
LocalSaveView::~LocalSaveView()=default;

void LocalSaveView::SetStatusFrame(LocalSaveMenus::StatusFrame present) {
    if (data) data->files->SetStatusFrame(std::move(present));
    else statusFrame=std::move(present);
}

void LocalSaveView::Initialize(lua_State* L,SessionLaunchQueue& queue,ID3DDeviceResources& device,
                               ScenePainter& painter,int w,int h) {
    if (data) return;
    data=std::make_unique<Data>(L,queue,device,painter,w,h);
    data->files->SetStatusFrame(std::move(statusFrame));
}

bool LocalSaveView::Open(LocalSaveMenus::Write writer,bool campaign,LocalSaveMenus::Read read,bool dlc) {
    if (!data) return false;
    auto& d=*data;
    d.Reset();
    auto& files=*d.files;
    if (campaign) files.SetCampaignReader(std::move(read));
    else files.SetSkirmishReader(std::move(read));
    if (!(writer?files.OpenSave(std::move(writer),campaign,dlc):files.OpenLoad(campaign,dlc))) return false;
    for (auto* scene:d.display.scenes) {
        if (!d.painter.PrepareLayers(*scene,d.lua)) throw std::runtime_error(d.painter.Error());
    }
    if (auto* list=Rows();list && !d.painter.PrepareList(*list))
        throw std::runtime_error(d.painter.Error());
    return true;
}

bool LocalSaveView::Visible() const { return data && (data->files->Visible() || DialogOpen()); }
bool LocalSaveView::DialogOpen() const { return data && data->files->Dialog().IsOpen(); }
bool LocalSaveView::Captured() const { return data && data->runtime.host.capture; }
Element* LocalSaveView::Find(const char* name) const {
    auto* scene=data?data->Current():nullptr;
    return scene?scene->Find(name):nullptr;
}
Element* LocalSaveView::Pick(int x,int y) const {
    if (Captured()) return data->runtime.host.capture;
    auto* scene=data?data->Current():nullptr;
    return scene?scene->Pick(x,y,false):nullptr;
}
ListBox* LocalSaveView::Rows() const {
    auto* item=Find("lb_manager");
    return item?data->files->List(*item):nullptr;
}

void LocalSaveView::Pointer(EMauiEventType type,int x,int y,int key,int wheel) {
    if (!Visible()) return;
    auto& d=*data;
    MauiEvent event;
    event.x=float(x);
    event.y=float(y);
    event.keyCode=key;
    // Edit boxes check Maui's Left modifier before they acquire focus.
    // The initial focus on Save is lost when a prompt opens.
    const bool down=type==MET_ButtonPress || type==MET_ButtonDClick;
    if (down?key==1:type!=MET_ButtonRelease && d.button==1) event.modifiers|=8u;
    event.wheelRotation=wheel;
    event.wheelDelta=120;
    auto* item=type==MET_MouseExit?nullptr:Pick(x,y);
    if (item!=d.hover) {
        event.type=MET_MouseExit;
        d.Send(d.hover,event);
        d.hover=item;
        event.type=MET_MouseEnter;
        d.Send(d.hover,event);
    }
    event.type=type;
    if (down) {
        d.pressed=item;
        d.button=key;
    }
    if (type==MET_ButtonRelease) {
        auto* target=Captured()?d.runtime.host.capture:(key==d.button?d.pressed:nullptr);
        d.pressed=nullptr;
        d.button=0;
        d.Send(target,event);
        if (!Visible()) d.Reset();
    } else if (type!=MET_MouseExit) d.Send(item,event);
}
void LocalSaveView::CancelPointer() {
    if (!data) return;
    auto& d=*data;
    if (Captured()) Pointer(MET_ButtonRelease,-1,-1,d.button);
    if (d.hover) Pointer(MET_MouseExit,-1,-1);
    d.Reset();
}

void LocalSaveView::Character(int code,unsigned modifiers) {
    if (!Visible() || DialogOpen()) return;
    auto* target=data->runtime.edits.Current();
    if (!target) target=Find("lb_manager");
    MauiEvent event;
    event.type=MET_Char;
    event.keyCode=code;
    event.modifiers=modifiers;
    data->Send(target,event);
}

void LocalSaveView::Confirm(bool accept) {
    auto* target=Find(accept?"b_01":"b_03");
    if (DialogOpen()) {
        auto* no=Find("b_2_2");
        target=no && no->visible?(accept?Find("b_1_2"):no):Find("b_1_1");
    }
    if (!target || !target->enabled || !target->visible) return;
    MauiEvent event;
    event.keyCode=1;
    event.x=float(target->rect.x0+target->rect.x1)*.5f;
    event.y=float(target->rect.y0+target->rect.y1)*.5f;
    for (auto type:{MET_ButtonPress,MET_ButtonRelease}) {
        event.type=type;
        data->Send(target,event);
    }
    data->Reset();
}

void LocalSaveView::Resize(int w,int h) {
    if (data) data->runtime.Resize(w,h);
}

bool LocalSaveView::Draw(PrimBatcher& batch,const ScenePainter::State& view,float elapsed) {
    if (!Visible()) return true;
    auto& d=*data;
    d.runtime.ticks.Update(elapsed,&d.runtime.stack);
    d.files->Dialog().Update(elapsed);
    auto state=view;
    state.hover=d.hover;
    state.pressed=d.pressed;
    state.list=[&d](const Element& item) { return d.files->List(item); };
    return d.painter.Draw(batch,d.display,0,state);
}
std::string LocalSaveView::TakeLoad() { return data?data->files->TakeLoad():std::string{}; }
const std::string& LocalSaveView::LastError() const {
    static const std::string empty;
    return data?data->files->LastError():empty;
}
const std::string& LocalSaveView::LastSaved() const {
    static const std::string empty;
    return data?data->files->LastSaved():empty;
}
} // namespace Moho::ui
