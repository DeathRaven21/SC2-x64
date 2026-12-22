#pragma once
#include "UIScene.h"
#include "gpg/Geometry.h"
#include <list>
#include <set>

namespace Moho::ui {

// The game sorts plain display hooks by function address. A hook can add or
// remove another hook while the current dispatch is walking the active set.
class SceneDisplay {
public:
    using Callback=void(*)();
    static SceneDisplay& Get();
    void RegisterResize(Callback fn) { resize.Add(fn); }                        // 0xb27670
    void UnregisterResize(Callback fn) { resize.Remove(fn); }                   // 0xb27710
    void Resize(int width,int height) { Resize(scenes,width,height); }           // 0xb26f50
    template<class Scenes> void Resize(const Scenes& list,int width,int height) {
        for (auto* scene:list) scene->Arrange(width,height);
        resize.Notify(true);
    }

    void RegisterUpdate(Callback fn) { update.Add(fn); }                        // 0xb273f0
    void UnregisterUpdate(Callback fn) { update.Remove(fn); }                   // 0xb27490
    void NotifyUpdate() { update.Notify(false); }                              // 0xb267e0

    template<class Batch> static void SetProjection(Batch& batch,int width,int height) { // 0xb26940
        float w=float(width),h=float(height);
        batch.SetProjection(gpg::Matrix4{{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                                         {w/-w-1/w,h/h+1/h,.5f,1}}});
        batch.SetView(gpg::Matrix4{{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
    }
    template<class Batch,class Visitor>
    void Draw(unsigned head,Batch& batch,int width,int height,Visitor&& visit) const { // 0xb268d0
        if (!visible || head) return;
        SetProjection(batch,width,height);
        batch.Select("TAlphaBlendLinearSampleNoDepth");
        for (auto* scene:scenes) if (scene->visible) visit(*scene);
        batch.Flush();
    }

    bool visible=true;                                                         // 0x18f2528
    std::vector<Scene*> scenes;                                                 // 0x18f2434
    static void CheckPending(std::size_t);
    static void CheckActive(std::size_t);
    template<class... Args> struct Callbacks {
        using Callback=void(*)(Args...);
        std::set<Callback> active;
        std::list<Callback> additions,removals;
        void Add(Callback);
        void Remove(Callback);
        void Notify(bool addFirst,Args...);
        void InsertPending();
        void ErasePending();
    };
private:
    Callbacks<> resize,update;                                                   // 0x18f24a4, 0x18f245c
};
} // namespace Moho::ui
