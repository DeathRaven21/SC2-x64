#pragma once
#include "UISceneEntries.h"
#include "UISceneAnimation.h"

namespace Moho::ui {
class SceneDisplay;
class SceneTextures;
class SceneTicks;

struct SceneStackHost {
    explicit SceneStackHost(gpg::BdfIO& io) : files(io) {}
    gpg::BdfIO& files;
    int width=0,height=0;
    const gpg::Rect2i* viewport=nullptr;
    std::function<std::string(const char*)> resolve;
    std::function<void(Element&,float)> update;
    SceneDisplay* display=nullptr;
    SceneTextures* textures=nullptr;
    Element* current=nullptr;                                                  // 0x18ca548
    Element* capture=nullptr;                                                  // 0x18f2568
    SceneTicks* ticks=nullptr;
    ID3DDeviceResources* device=nullptr;
};

// The host and display outlive this stack. Each Load returns a borrowed
// scene, stable until Remove or Clear. Reordering never relocates a scene.
class SceneStack {
    SceneStackHost& host;
    SceneEntries entries;
    void Release(SceneEntry&);
public:
    explicit SceneStack(SceneStackHost& h) : host(h) {}
    ~SceneStack() { Clear(); }
    SceneStack(const SceneStack&)=delete;
    SceneStack& operator=(const SceneStack&)=delete;
    Scene* Load(const char* alias,const char* name);                           // 0xb26ad0
    void Remove(const char* alias);                                            // 0xb26c20
    void Clear();                                                             // 0xb26490
    void Raise(Scene* scene);
    void Lower(Scene* scene);
    void Update(float elapsed);
    Scene* Find(const char* alias) const { return FindScene(entries,alias); }
    SceneAnimations* Animations(Scene*);
    const SceneEntries& Entries() const { return entries; }
};
} // namespace Moho::ui