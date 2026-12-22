#pragma once
#include "gpg/Controller.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>

struct lua_State;
namespace Moho {
class LuaObject;

// The state reference follows the source of an event. The snapshot travels
// with the event, including when it is queued for the next input frame.
struct JoystickEvent {
    using State=gpg::ial::Controller::CONTROLLER_STATE;
    int type=0,button=0,stick=0,trigger=0;
    State* live;
    State state;
    float time=0;

    explicit JoystickEvent(State& current) : live(&current),state(current) {}    // 0x9a3140
    void Assign(const JoystickEvent&);                                         // 0x9a3170
    int Code() const;                                                         // 0x9a1810
    void CopyStick(const JoystickEvent&);                                      // 0x9a1c60
    void CopyTrigger(const JoystickEvent&);                                    // 0x9a1cb0
};

class CJoyEventMapper {
public:
    using Bindings=std::map<unsigned,int>;
private:
    std::array<std::string,32> names;
    Bindings bindings;
    void LoadNames(const LuaObject&);                                           // 0x9a11b0
    void LoadBindings(const LuaObject&);                                        // 0x9a1330
    void Load(lua_State*);                                                      // 0x9a1a40
    void Dump() const;                                                         // 0x9a18d0
    void RemapState(JoystickEvent&,const JoystickEvent&) const;                 // 0x9a1d00
public:
    explicit CJoyEventMapper(lua_State* L) { Initialize(L); }                   // 0x9a1080
    bool Initialize(lua_State*);                                               // 0x9a1110
    std::string Name(unsigned) const;                                          // 0x9a1550
    int Index(const std::string&) const;                                       // 0x9a1660
    int Lookup(int code) const;                                                // 0x9a1be0
    int Reverse(int code) const;                                               // 0x9a1c20
    int MapButton(int button) const;                                           // 0x9a1fa0
    int UnmapButton(int button) const;                                         // 0x9a1ff0
    JoystickEvent Remap(JoystickEvent&) const;                                 // 0x9a1e50
};
} // namespace Moho
