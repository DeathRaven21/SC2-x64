#include "CameraList.h"
#include "CameraEvents.h"
#include "CameraImpl.h"
#include "Localization.h"
#include "SimConsoleCommands.h"
#include <algorithm>
#include <cstring>

namespace Moho {

CameraUpdate& CameraList::Add(CameraImpl& camera) {
    entries.push_back({&camera,std::make_unique<CameraUpdate>()});
    return *entries.back().update;
}

void CameraList::Remove(CameraImpl& camera) {
    entries.erase(std::remove_if(entries.begin(),entries.end(),
        [&camera](const Entry& entry) { return entry.camera==&camera; }),entries.end());
}

CameraImpl* CameraList::Find(const char* name) const {
    for (auto it=entries.rbegin();it!=entries.rend();++it)
        if (!std::strcmp(it->camera->tracking.name.c_str(),name)) return it->camera;
    return nullptr;
}

std::vector<CameraImpl*> CameraList::Cameras() const {
    std::vector<CameraImpl*> result;
    for (const auto& entry:entries) result.push_back(entry.camera);
    return result;
}

std::vector<draw::Camera> CameraList::Views() const {
    std::vector<draw::Camera> result;
    for (const auto& entry:entries)
        if (_stricmp(entry.camera->tracking.name.c_str(),"MiniMap"))
            result.push_back(entry.camera->View());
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
