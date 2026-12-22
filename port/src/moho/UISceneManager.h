#pragma once
#include "LuaObject.h"
#include <cstdint>
#include <functional>
#include <vector>

namespace Moho {
class SoundManager;

class UISceneController {                                                     // 0x139c4d8
public:
    virtual ~UISceneController()=default;
    virtual void Initialize()=0;
    virtual void Shutdown()=0;
    virtual void SetActive(bool)=0;
    virtual void Configure(LuaObject) {}                                       // 0xa6d180
    virtual void OnEvent(int) {}                                               // 0xa6d1c0
    virtual bool Initialized() const { return initialized; }                    // 0xa6d1d0
protected:
    bool initialized=false;
};

// Scene definitions borrow their controllers. The controllers and the Lua
// state referenced by parameters must remain alive until the manager closes.
class CUISceneManager {
public:
    struct Transition {
        int event,target;
        bool history=false;
    };
    struct Scene {
        int parent=-1,initial=-1;
        std::vector<Transition> transitions;
        UISceneController* controller=nullptr;
        LuaObject parameters;
        bool persistent=false;
        std::vector<int> dependencies;
        std::function<void()> onInitial;
    };
    explicit CUISceneManager(SoundManager* sound=nullptr) : sound(sound) {}
    CUISceneManager(const CUISceneManager&)=delete;
    CUISceneManager& operator=(const CUISceneManager&)=delete;
    virtual ~CUISceneManager();                                                 // 0xa6d2c0

    void Configure(std::vector<Scene>,int active);
    void Shutdown();                                                           // 0xa6d3f0
    void Enter(int);                                                           // 0xa6d4c0
    void Leave(int);                                                           // 0xa6d7a0
    UISceneController* Current() const;                                         // 0xa6d8a0
    UISceneController* Parent() const;                                          // 0xa6d8d0
    bool Dispatch(int event);                                                  // 0xa6d900
    bool IsIn(int scene) const;                                                // 0xa6d920
    int FindTransition(int scene,bool& history) const;                         // 0xa6d930
    int Active() const { return active; }
    int Processing() const { return processing; }
    int Event() const { return event; }
    int LastChild(int scene) const;
    const std::vector<int>& Entering() const { return entering; }
    const std::vector<int>& Leaving() const { return leaving; }
    void ClearQueues() { entering.clear(); leaving.clear(); }
    static void CheckSize(std::size_t size);                                  // 0xa6de20
    static void CheckControllerCount(std::size_t count);                        // 0xa6def0
protected:
    static constexpr std::uint32_t Unhandled=0x80000000u,Handled=0x40000000u;
    static constexpr int Stay=0x20000000;
    virtual std::uint32_t OnEvent();                                           // 0xa6d9d0
    virtual void OnEnter();                                                    // 0xa6da40
    virtual void OnExit();                                                     // 0xa6da70
private:
    struct Path {
        std::vector<int> nodes;
        int lastChild=-1;
    };
    SoundManager* sound;
    std::vector<Scene> scenes;
    std::vector<Path> paths;
    std::vector<int> visited,entering,leaving;
    int active=-1,processing=-1,event=-1;
    int ExitPath(int target);                                                  // 0xa6e1c0
    void EnterPath(int target,int from,bool history);                           // 0xa6e310
    int Follow(int target,std::size_t start,bool history);                      // 0xa6e570
    bool Contains(int scene,int ancestor) const;                               // 0xa6e660
};
} // namespace Moho
