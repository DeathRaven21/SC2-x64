#pragma once
#include "ReplayControls.h"
#include "UISceneDraw.h"
#include <functional>
#include <optional>

namespace Moho { class UserWorldInput; }
namespace Moho::ui {
class ReplayHud {
    Scene scene;
    bool ready=false,shown=true,paused=false,finished=false; // 0xbf7840
    int displayedSpeed=-1;
    bool Attach();
    void SetPauseButton(bool);
public:
    bool Initialize(ScenePainter&,lua_State*,int width,int height);
    bool Initialize(Scene&&);
    const Scene* Panel() const { return ready?&scene:nullptr; } // 0xbf7830
    bool Shown() const { return shown; }
    bool Paused() const { return paused; }
    bool Finished() const { return finished; }
    int DisplayedSpeed() const { return displayedSpeed; }
    // No session is a valid state when tearing down a replay.
    using Release=std::function<void(const char*)>;
    void Shutdown(bool controller=false,std::optional<bool> replay=std::nullopt,
                  const Release& unbind={},const Release& remove={});
    // The replay button has its own state, independent of other pause requests.
    bool TogglePause(UserWorldInput& input);                     // 0xbf7dd0
    void Update(int tick,float fraction,int speed,bool finished);
    void Update(int tick,float fraction,int speed,bool paused,bool finished);
    void Resize(int width,int height);
    const Element* Find(const char*) const;
    bool Hit(int x,int y) const;
    const Element* Hover(int x,int y) const;
    const Element* Pick(int x,int y) const;
    ReplayAction Click(const Element&,unsigned button=1) const;
    bool Draw(PrimBatcher&,ScenePainter&,const ScenePainter::State&);
};
} // namespace Moho::ui
