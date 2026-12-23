#pragma once
#include <memory>
#include <string>

namespace Moho {
class PrimBatcher;
class Joystick;
class CScriptObject;
class UserOrderContext;
class UserWorldInput;
struct JoystickEvent;
struct WorldCursorState;
namespace ui {
class HudCommandAction;
struct HudCommandScene;
class ScenePainter;

// Controller order scenes for one match. The user VM, view and painter must
// outlive this object. The host chooses when the world has joystick focus.
class HudGamepad {
    struct State;
    std::unique_ptr<State> state;
public:
    HudGamepad(UserOrderContext&,UserWorldInput&,ScenePainter&);
    ~HudGamepad();
    bool Load(int width,int height);
    HudCommandAction& Actions();
    const HudCommandScene& Layout() const;
    bool Handle(const Joystick&,const JoystickEvent&,WorldCursorState&,CScriptObject* target=nullptr);
    bool Focused() const;
    void Suspend(bool);
    bool Tick(int tick,float fraction,float elapsed,bool retainMenu=false);
    bool Draw(PrimBatcher&);
    const std::string& Error() const;
};
} // namespace ui
} // namespace Moho
