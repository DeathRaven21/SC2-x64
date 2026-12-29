#pragma once
#include "Console.h"
#include "UISceneBuiltins.h"
#include "UISceneScripts.h"
#include "UISceneStack.h"
#include "UISceneEditInput.h"
#include "UISceneTextures.h"
#include "UISceneTicks.h"

namespace Moho::ui {
class SceneMovie;

class SceneCommands {
    CConFunc load,close;
public:
    explicit SceneCommands(Console&);                                          // 0x108ee70,0x108eeb0
};

// The active UI owns a single stack on its thread. File access, display
// and the script state outlive the runtime. The console can outlive all
// of them and has no scene target outside a runtime.
class SceneRuntime {
    SceneRuntime* previous;
public:
    explicit SceneRuntime(gpg::BdfIO&,SceneDisplay& display=SceneDisplay::Get()); // 0xb25a40
    ~SceneRuntime();                                                          // 0xb25e90
    SceneRuntime(const SceneRuntime&)=delete;
    SceneRuntime& operator=(const SceneRuntime&)=delete;
    void Resize(int width,int height);
    static SceneRuntime* Current();

    SceneTicks ticks;
    SceneTextures textures;
    SceneScripts scripts;
    SceneStackHost host;
    SceneStack stack;
    SceneBuiltins builtins;
    SceneActions actions;
    bool disabled=false;                                                      // 0x18f25ac
    std::function<void(bool)> inputChanged;                                    // 0x18f24c8
    std::function<SceneMovie*(Element&)> movie;
    SceneEditInput edits;

    void Initialize(SceneScriptHost);
    void ResumeMovies() const;                                                // 0xb270c0
    void SetInputDisabled(bool);                                              // 0xb284d0
};
} // namespace Moho::ui