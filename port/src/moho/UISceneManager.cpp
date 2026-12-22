#include "UISceneManager.h"
#include "LuaTable.h"
#include "SoundManager.h"
#include "gpg/Str.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {

void CUISceneManager::CheckSize(std::size_t size) {
    if (size>0x0fffffffu) throw std::length_error("vector<T> too long");
}
void CUISceneManager::CheckControllerCount(std::size_t count) {
    if (count>0x3fffffffu) throw std::length_error("vector<T> too long");
}

void CUISceneManager::Configure(std::vector<Scene> next,int first) {
    CheckSize(next.size());
    CheckControllerCount(next.size());
    auto valid=[&](int index) { return index>=0 && std::size_t(index)<next.size(); };
    if (first!=-1 && !valid(first)) throw std::out_of_range("UI scene index");
    std::vector<Path> built(next.size());
    for (std::size_t i=0;i<next.size();++i) {
        auto& scene=next[i];
        auto& path=built[i].nodes;
        for (int id=int(i);id!=-1;id=next[id].parent) {
            if (!valid(id) || path.size()>=next.size())
                throw std::invalid_argument("Invalid UI scene hierarchy");
            path.push_back(id);
        }
        std::reverse(path.begin(),path.end());
        if (scene.initial!=-1 && (!valid(scene.initial) || next[scene.initial].parent!=int(i)))
            throw std::invalid_argument("Invalid initial UI scene");
        for (int id:scene.dependencies)
            if (!valid(id)) throw std::out_of_range("UI scene dependency");
        for (auto& t:scene.transitions)
            if (t.target!=Stay && !valid(t.target)) throw std::out_of_range("UI scene transition");
    }
    Shutdown();
    scenes=std::move(next);
    paths=std::move(built);
    active=processing=first;
    event=-1;
    ClearQueues();
}

CUISceneManager::~CUISceneManager() { Shutdown(); }
void CUISceneManager::Shutdown() {
    for (auto& scene:scenes)
        if (auto* p=scene.controller; p && p->Initialized()) p->Shutdown();
    paths.clear();
    active=processing=-1;
}

void CUISceneManager::Enter(int id) {
    auto& scene=scenes.at(id);
    if (LuaIsTable(scene.parameters)) {
        auto cue=LuaRawField(scene.parameters,"musicCue");
        if (cue.Type()==LUA_TSTRING) {
            auto& manager=sound ? *sound : SoundManager::Get();
            std::string text=cue.PushArgument().ToString();
            lua_pop(cue.State(),1);
            if (manager.settings.verbose)
                manager.log(gpg::STR_Printf("MUSIC : Activating cue [%s]",text.c_str()).c_str());
            manager.ActivateMusicCue(text);
        }
    }
    auto* target=scene.controller;
    if (target && !scene.persistent && !target->Initialized()) target->Initialize();
    for (int dependency:scene.dependencies) {
        auto* p=scenes[dependency].controller;
        if (p && !p->Initialized()) p->Initialize();
    }
    if (target) {
        target->Configure(scene.parameters);
        target->SetActive(true);
    }
}
void CUISceneManager::Leave(int id) {
    auto& scene=scenes.at(id);
    auto* target=scene.controller;
    if (target) target->SetActive(false);
    for (int dependency:scene.dependencies) {
        auto* p=scenes[dependency].controller;
        if (p && p->Initialized()) p->Shutdown();
    }
    if (target && !scene.persistent && target->Initialized()) target->Shutdown();
}

UISceneController* CUISceneManager::Current() const {
    return active==-1 ? nullptr : scenes[active].controller;
}
UISceneController* CUISceneManager::Parent() const {
    int parent=active==-1 ? -1 : scenes[active].parent;
    return parent==-1 ? nullptr : scenes[parent].controller;
}
int CUISceneManager::LastChild(int id) const { return paths.at(id).lastChild; }
bool CUISceneManager::Contains(int id,int ancestor) const {
    const auto& path=paths[id].nodes;
    return std::find(path.rbegin(),path.rend(),ancestor)!=path.rend();
}
bool CUISceneManager::IsIn(int id) const {
    return active!=-1 && (active==id || Contains(active,id));
}
int CUISceneManager::FindTransition(int id,bool& history) const {
    if (paths.empty()) return -1;
    while (id!=-1) {
        for (auto& t:scenes.at(id).transitions)
            if (t.event==event) {
                history=t.history;
                return t.target;
            }
        id=scenes[id].parent;
    }
    return -1;
}
bool CUISceneManager::Dispatch(int key) {
    if (paths.empty()) return false;
    event=key;
    visited.clear();
    for (int id=active;id!=-1;id=scenes[id].parent) {                          // 0xa6e0b0
        visited.push_back(id);
        if (!(OnEvent() & Unhandled)) return true;
    }
    return false;
}
std::uint32_t CUISceneManager::OnEvent() {
    bool history=false;
    int target=FindTransition(processing,history);
    if (target==-1) return Unhandled;
    if (target==Stay) visited.clear();
    else {
        int from=ExitPath(target);
        EnterPath(target,from,history);
    }
    return Handled;
}
void CUISceneManager::OnEnter() {
    if (processing!=-1) entering.push_back(processing);
}
void CUISceneManager::OnExit() {
    if (processing!=-1) leaving.push_back(processing);
}

int CUISceneManager::ExitPath(int target) {
    int from=-1;
    auto exit=[&](int id) {
        processing=from=id;
        OnExit();
    };
    auto remember=[&](int child) {
        if (child==-1) return;
        int parent=scenes[child].parent;
        if (parent!=-1) paths[parent].lastChild=child;
    };
    for (int id:visited) {
        exit(id);
        remember(id);
    }
    int id=scenes[from].parent;
    while (id!=-1 && !Contains(target,id)) {
        exit(id);
        id=scenes[id].parent;
        // The second walk records the parent after advancing, at 0xa6e2a2.
        remember(id);
    }
    if (id==target) {
        exit(id);
        remember(id);
    }
    return from;
}

void CUISceneManager::EnterPath(int target,int from,bool history) {
    const auto& path=paths[target].nodes;
    const auto& previous=paths[from].nodes;
    auto it=std::find(path.begin(),path.end(),from);
    std::size_t start=0;
    if (it!=path.end()) start=std::size_t(it-path.begin());
    else {
        auto limit=std::min(path.size(),previous.size());
        while (start+1<limit && path[start]==previous[start]) ++start;
    }
    active=Follow(target,start,history);
}
int CUISceneManager::Follow(int target,std::size_t start,bool history) {
    auto& path=paths[target].nodes;
    for (std::size_t i=start;i<path.size();++i) {
        processing=path[i];
        OnEnter();
    }
    int id=processing=target;
    while (history && paths[id].lastChild!=-1) {
        id=processing=paths[id].lastChild;
        OnEnter();
    }
    while (scenes[id].initial!=-1) {
        id=processing=scenes[id].initial;
        if (scenes[id].onInitial) scenes[id].onInitial();
        OnEnter();
    }
    return id;
}
} // namespace Moho
