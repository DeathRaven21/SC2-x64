#include "TransmissionHud.h"
#include "AniLuaInternal.h"
#include "BackgroundTask.h"
#include "Disk.h"
#include "Localization.h"
#include "LuaTable.h"
#include "Path.h"
#include "SoundManager.h"
#include "gpg/Str.h"
#include <algorithm>
#include <climits>

namespace Moho::ui {
namespace {
TransmissionHud& Bound(lua_State* L) { return *static_cast<TransmissionHud*>(LuaBindingContext(L)); }

int DisplayPIP(lua_State* L) {                                                // 0xbf71b0
    auto arg=[L](int i) {
        auto* s=LuaArgument(L,i).ToString();
        return std::string(s?s:"");
    };
    auto caption=arg(6);
    auto extra=LuaArgument(L,5).ToNumber(),duration=LuaArgument(L,4).ToNumber();
    auto cue=arg(3),bank=arg(2),movie=arg(1);
    Bound(L).Display(movie,bank,cue,duration,extra,caption);
    return 0;
}

int PreloadPIP(lua_State* L) {                                                // 0xbf73f0
    if (!lua_istable(L,1)) return 0;
    std::vector<std::string> files;
    for (LuaTableIterator it(LuaObject(L,1));it;++it) {
        auto& value=it.Value();
        if (value.Type()!=LUA_TSTRING || !value.Push()) continue;
        files.emplace_back(lua_tostring(L,-1));
        lua_pop(L,1);
    }
    Bound(L).Preload(std::move(files));
    return 0;
}

const LuaBinding bindings[]{
    {"DisplayPIP","DisplayPIP() - Start the picture in picture dialog",ani_lua::Invoke<DisplayPIP>},
    {"PreloadPIP","PreloadPIP() - Preload PIP",ani_lua::Invoke<PreloadPIP>}
};

void Request(const std::string& file,const std::function<void(const char*)>& load) {
    // Only the emptiness check uses a trimmed string. The disk request
    // keeps the supplied path and replaces its extension.
    if (gpg::STR_Trim(file.c_str()).empty()) return;
    auto path=PATH_ChangeExtension(file.c_str(),"usm");
    if (load) load(path.c_str());
    else DISK_Preload(path.c_str());
}

void Evict(const std::string& file,const TransmissionHost& host) {
    auto path=PATH_ChangeExtension(file.c_str(),"usm");
    if (host.evict) host.evict(path.c_str());
    else DISK_Evict(path.c_str());
}
} // namespace

void TransmissionHud::Register(lua_State* L) {
    RegisterLuaBindings(L,bindings,2,this);
}

void TransmissionHud::Register(LuaInitGroups& groups) {
    displayForm=std::make_unique<CScrLuaBinder>(groups.user,bindings[0],"<global>",nullptr,this);
    preloadForm=std::make_unique<CScrLuaBinder>(groups.user,bindings[1],"<global>",nullptr,this);
}

bool TransmissionHud::Initialize() {
    visible=false;
    remaining=0;
    option=0;
    scene=host.load?host.load("pip","hud_pip"):nullptr;
    if (!scene) return false;
    head=scene->Find("pip_head");
    dialog=scene->Find("label_dialog");
    name=scene->Find("label_name");
    if (auto* e=scene->Find("speaker_movie")) movie=std::make_unique<SceneMovie>(*e,host.movies);
    SetVisible(false);
    return name && dialog;
}

void TransmissionHud::Shutdown() {
    task={};
    movie.reset();
    if (host.remove) host.remove("pip");
    scene=nullptr;
    name=dialog=head=nullptr;
    ClearFiles();
}

void TransmissionHud::SetVisible(bool show) {
    if (!scene) return;
    visible=show;
    host.transitions.SetVisible(*scene,show);
    if (!show && movie) movie->Stop();
}

void TransmissionHud::ClearFiles() {
    for (const auto& file:files) Evict(file,host);
    files.clear();
}

void TransmissionHud::Preload(std::vector<std::string> paths) {
    ClearFiles();
    files=std::move(paths);
    std::sort(files.begin(),files.end());
    for (const auto& file:files) Request(file,host.preload);
}

void TransmissionHud::Display(const std::string& file,const std::string& bank,const std::string& cue,
                              float duration,float extra,const std::string& caption) {
    if (!scene) return;
    remaining=duration;
    option=extra>=-0x1p31f && extra<0x1p31f?int(extra):INT_MIN;
    auto colon=caption.find(':');
    auto speaker=caption.substr(0,colon);
    // The original adds two to the signed search result, including -1.
    auto first=colon==std::string::npos?1:colon+2;
    auto line=first<caption.size()?caption.substr(first):std::string{};
    for (char c:{'[',']','{','}'})
        speaker.erase(std::remove(speaker.begin(),speaker.end(),c),speaker.end());
    name->style.text=LOC(host.lua,speaker.c_str());
    dialog->style.text=LOC(host.lua,line.c_str());
    if (host.layout) host.layout(*dialog,text);
    if (host.controller) {
        int pixels=int(unsigned(dialog->rect.y1)-unsigned(dialog->rect.y0));
        text.scrolling=text.PageSize(pixels)<int(text.lines.size());
        if (text.scrolling) text.speed=float(text.lines.size())/duration;
    }
    host.transitions.SetVisible(*scene,visible);
    if (movie) {
        path=file;
        auto load=[value=path,preload=host.preload] { Request(value,preload); }; // 0xbf65c0
        task={};
        if (host.start) task=host.start(std::move(load));
        else {
            auto pending=std::make_shared<CBackgroundTask>("Load PIP",
                [load=std::move(load)](CBackgroundTaskControl&) { load();return true; });
            task=[pending] { return pending->Status()==BackgroundStatus::Completed; };
            pending->Start();
        }
    }
    auto source=bank+cue;
    if (host.acquire) hasSound=host.acquire(source.c_str(),sound);
    else {
        SoundManager::Get().GetEvent(source.c_str(),sound);
        hasSound=sound.event!=nullptr;
    }
}

void TransmissionHud::Tick(float delta) {
    if (!scene) return;
    if (task) {
        if (!task()) return;
        task={};
        movie->Open(path.c_str(),false,false);
        movie->Play();
        Evict(movie->path,host);
        if (hasSound) {
            if (host.play) host.play(sound);
            else sound.Start();
        }
        SetVisible(true);
    } else if (visible) {
        if (remaining>0) remaining-=delta;
        else SetVisible(false);
    }
}
} // namespace Moho::ui
