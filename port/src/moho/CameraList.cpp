#include "CameraList.h"
#include "CameraVector.h"
#include "CameraEvents.h"
#include "CameraImpl.h"
#include "CameraLua.h"
#include "LuaFactory.h"
#include "STIMap.h"
#include "Localization.h"
#include "SimConsoleCommands.h"
#include <algorithm>
#include <cstring>

namespace Moho {

CameraImpl::~CameraImpl() {
    // A caller can destroy a camera through its event or script base.
    if (owner) owner->Detach(*this).release();
}

CameraList::~CameraList() { Shutdown(); }

CameraImpl& CameraList::Create(const char* name,const STIMap& map,lua_State* state,
                               GameTimeSource::Sample sample) {
    auto camera=std::make_unique<CameraImpl>(map.Width(),map.Height());        // 0x9bb9a0
    camera->tracking.name=name;
    defaults.Apply(*camera);
    camera->SetExpanded(true);
    camera->strength=1;
    camera->InstallClocks(std::move(sample));
    if (state) camera->Initialize(CameraLuaFactory().Get(state));              // 0x9c8530
    camera->SetViewport({0,0},{1,1});
    camera->ResetWorld(map);
    if (state) defaults.Load(state,*camera,"/lua/system/CameraDefaults.lua",
                             "CurrentCameraDefaults",this);
    auto* result=camera.get();
    InsertCameraEntry(entries,entries.size(),
                      Entry{result,std::move(camera),std::make_unique<CameraUpdate>()});
    result->owner=this;
    return *result;
}

void CameraList::Shutdown(std::vector<std::unique_ptr<CameraImpl>>* skipped) {
    // The original increments the index even though a camera destructor
    // removes its own entry. Keep the skipped cameras available to the host
    // until the registry has been released, without leaving dangling owners.
    if (skipped) skipped->reserve(skipped->size()+entries.size());
    for (std::size_t i=0;i<entries.size();++i)
        if (entries[i].owner) Remove(*entries[i].camera);
    for (auto& entry:entries) if (entry.owner) {
        entry.owner->owner=nullptr;
        if (skipped) skipped->push_back(std::move(entry.owner));
    }
    std::vector<Entry>().swap(entries);
}

CameraUpdate& CameraList::Add(CameraImpl& camera) {
    InsertCameraEntry(entries,entries.size(),Entry{&camera,{},std::make_unique<CameraUpdate>()});
    return *entries.back().update;
}

std::unique_ptr<CameraImpl> CameraList::Detach(CameraImpl& camera) {
    std::unique_ptr<CameraImpl> result;
    if (camera.owner==this) {
        camera.owner=nullptr;
        for (auto& entry:entries)
            if (entry.owner.get()==&camera) {
                result=std::move(entry.owner);
                break;
            }
    }
    entries.erase(std::remove_if(entries.begin(),entries.end(),
        [&camera](const Entry& entry) { return entry.camera==&camera; }),entries.end());
    return result;
}

void CameraList::Remove(CameraImpl& camera) { Detach(camera); }

CameraImpl* CameraList::Find(const char* name) const {
    for (auto it=entries.rbegin();it!=entries.rend();++it)
        if (!std::strcmp(it->camera->tracking.name.c_str(),name)) return it->camera;
    return nullptr;
}

std::vector<CameraImpl*> CameraList::Cameras() const {
    std::vector<CameraImpl*> result;
    for (const auto& entry:entries)
        InsertCameraEntry(result,result.size(),entry.camera);                   // 0x9c7df0
    return result;
}

std::vector<draw::Camera> CameraList::Views() const {
    std::vector<draw::Camera> result;
    for (auto* camera:Cameras())
        if (_stricmp(camera->tracking.name.c_str(),"MiniMap"))
            InsertCameraView(result,result.size(),camera->View());
    return result;
}

void CameraList::Advance(const STIMap& map,float fraction,float seconds,const CameraScene* scene,
                         bool cinematic,SharedRandom* random) {
    for (const auto& entry:entries)
        entry.update->Advance(*entry.camera,map,fraction,seconds,scene,cinematic,random);
}

void CameraList::Apply(const UserEntityMap& entities,const SimFrame& frame) {
    for (const auto& entry:entries) ApplyCameraEvents(*entry.camera,entities,frame);
}

namespace {
void Track(SimConsoleContext& view,const CameraList& cameras,const ConsoleArgs& args) {
    if (!view.session) {
        ConsolePrint("%s",LOC(view.lua,"<LOC _No_session>").c_str());
        return;
    }
    for (std::size_t i=1;i<args.size();++i) {
        auto* camera=cameras.Find(args[i].c_str());
        if (!camera) continue;
        UserSelection selection;
        for (const auto& [id,link]:view.selected)
            if (auto* entity=link.Get()) selection.try_emplace(entity,entity);
        if (selection.empty() || selection.begin()->first==camera->TrackedEntity())
            camera->StopTracking();
        else camera->FocusSelection(selection,true,camera->Distance(),0);
    }
}
} // namespace

CameraTrackingConsole::CameraTrackingConsole(Console& console,SimConsoleContext& view,const CameraList& cameras)
    : mTrack(console,"UI_TrackUnit","track selected units.",
             [&view,&cameras](const ConsoleArgs& args) { Track(view,cameras,args); }) {} // 0xa33220
} // namespace Moho
