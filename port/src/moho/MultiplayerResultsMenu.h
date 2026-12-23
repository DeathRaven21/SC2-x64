#pragma once
#include "MultiplayerSummary.h"
#include <set>

namespace Moho {
namespace ui { class SceneRuntime; }
class FrontendSkirmish;
class SCGameSessionManager;

// The launched manager, world, script state and scene runtime outlive this
// binding. The frontend can release its own scenes before a match starts.
class MultiplayerResultsMenu {
    ui::SceneRuntime& runtime;
    GameSessionManager& manager;
    SCGameSessionServices& services;
    struct Binding {};
    std::shared_ptr<Binding> active=std::make_shared<Binding>();
    std::function<void()> oldInitialize,oldPopulate;
    std::function<void(bool)> oldToggle;
    ui::Scene* oldScene;
    bool oldVisible;
    std::set<std::string> bound;
    void Initialize();
    void Configure();
public:
    // Call before opening a skirmish. Keep this handle and the frontend's
    // services.summary with the launched game.
    static std::shared_ptr<SCGameSessionServices> Prepare(FrontendSkirmish&);
    MultiplayerResultsMenu(ui::SceneRuntime&,lua_State*,SCGameSessionManager&,
                           SCGameSessionServices&,std::shared_ptr<FrontendSummaryState> events={});
    // A v2 save restores the base manager. Its owner supplies the
    // same summary service, with no online chat binding.
    MultiplayerResultsMenu(ui::SceneRuntime&,lua_State*,GameSessionManager&,
                           SCGameSessionServices&,std::shared_ptr<FrontendSummaryState> events);
    ~MultiplayerResultsMenu();
    MultiplayerResultsMenu(const MultiplayerResultsMenu&)=delete;
    MultiplayerResultsMenu& operator=(const MultiplayerResultsMenu&)=delete;

    MultiplayerSummaryHost host;
    MultiplayerSummary menu{host};
    void Update();
    void Shutdown();
};
} // namespace Moho
