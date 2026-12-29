#pragma once
#include "MauiEvent.h"
#include "UISceneDraw.h"

class GameSessionManager;
namespace Moho {
struct LaunchInfoNew;
struct UserArmyContext;
namespace ui {
struct GamePauseHost;
class Scoreboard;

// Offline PC scene owner. A title launch lends its match manager. Older
// local saves and direct launches retain the equivalent encoded team data.
class LocalScoreView {
public:
    struct Services {
        lua_State* lua=nullptr;
        const UserArmyContext* armies=nullptr;
        std::function<int()> focusArmy;
        std::shared_ptr<GameSessionManager> manager;
        const LaunchInfoNew* launch=nullptr;
        const bool* uiHidden=nullptr;
        int width=0,height=0;
        ID3DDeviceResources* device=nullptr;
        ScenePainter* painter=nullptr;
        std::function<void(const char*)> play;
        std::function<void(bool)> hideWorld;
    };
    LocalScoreView();
    ~LocalScoreView();
    LocalScoreView(const LocalScoreView&)=delete;
    LocalScoreView& operator=(const LocalScoreView&)=delete;
    void Resize(int width,int height);
    bool Bind(GamePauseHost&,Services);
    // Campaigns and replay observers have the F2 callback without a scene.
    bool BindInactive(lua_State*,std::shared_ptr<GameSessionManager>);
    const Scoreboard* Board() const;
    bool Visible() const;
    bool ChatActive() const;
    void CloseChat();
    void Character(int code,unsigned modifiers=0);
    Element* Find(const char*) const;
    Element* Pick(int x,int y) const;
    void Pointer(EMauiEventType,int x,int y,int key=0,int wheel=0);
    void CancelPointer();
    void Update(float elapsed);
    bool Draw(PrimBatcher&,const ScenePainter::State&);
private:
    struct Data;
    std::unique_ptr<Data> data;
    struct Inactive;
    std::unique_ptr<Inactive> inactive;
};
} // namespace ui
} // namespace Moho
