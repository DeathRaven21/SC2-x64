#pragma once
#include "AudioEvent.h"
#include "LuaBinder.h"
#include "UISceneLabel.h"
#include "UISceneMovie.h"
#include "UISceneTransitions.h"
#include <functional>
#include <memory>

namespace Moho::ui {
struct TransmissionHost {
    lua_State* lua=nullptr;
    MauiMovieHost* movies=nullptr;
    bool controller=false;
    SceneTransitions transitions;
    std::function<Scene*(const char* alias,const char* name)> load;
    std::function<void(const char* alias)> remove;
    std::function<void(Element&,SceneLabel&)> layout;
    std::function<void(const char*)> preload,evict;
    // An explicit host can schedule the file request and supply a poll
    // function returning true only for the completed task state.
    using Pending=std::function<bool()>;
    std::function<Pending(std::function<void()>)> start;
    std::function<bool(const char*,SoundHandle&)> acquire;
    std::function<void(SoundHandle&)> play;
};

class TransmissionHud {
    TransmissionHost& host;
    std::unique_ptr<CScrLuaBinder> displayForm,preloadForm;
    std::vector<std::string> files;
    std::string path;
    SoundHandle sound;
    bool hasSound=false;
    TransmissionHost::Pending task;
    void ClearFiles();
public:
    explicit TransmissionHud(TransmissionHost& services):host(services) {}
    ~TransmissionHud() { if (scene || !files.empty()) Shutdown(); }
    TransmissionHud(const TransmissionHud&)=delete;
    TransmissionHud& operator=(const TransmissionHud&)=delete;

    void Register(lua_State*);
    void Register(LuaInitGroups&);
    bool Initialize();                                                       // 0xbf62d0
    void Shutdown();                                                         // 0xbf7000
    void Preload(std::vector<std::string>);                                   // 0xbf6420
    void Display(const std::string& file,const std::string& bank,const std::string& cue,
                 float duration,float extra,const std::string& caption);        // 0xbf66f0
    void Tick(float delta);                                                   // 0xbf6dc0
    void SetVisible(bool);                                                    // 0xbf6f80
    bool Pending() const { return bool(task); }
    const std::vector<std::string>& Files() const { return files; }
    const std::string& Path() const { return path; }

    Scene* scene=nullptr;
    Element *head=nullptr,*name=nullptr,*dialog=nullptr;
    std::unique_ptr<SceneMovie> movie;
    SceneLabel text;
    float remaining=0;
    int option=0;
    bool visible=false;
};
} // namespace Moho::ui
