#include "JoyEventMapper.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Pad=gpg::ial::Controller;
bool Button(int k) { return k>=0 && k<Pad::ButtonCount; }
bool Stick(int k) { return k==14 || k==15; }
bool Trigger(int k) { return k==16 || k==17; }

std::string Text(const LuaObject& item) {
    if (!item.Push()) return {};
    auto* L=item.State();
    const char* text=lua_tostring(L,-1);
    std::string result=text?text:"";
    lua_pop(L,1);
    return result;
}

LuaObject Import(lua_State* L,const char* path) {
    auto ref=LuaImport(L,path);
    if (!ref.Push()) return {};
    LuaObject result(L,-1);
    lua_pop(L,1);
    return result;
}
} // namespace

void JoystickEvent::Assign(const JoystickEvent& src) {
    if (&src==this) return;
    type=src.type;
    time=src.time;
    button=src.button;
    stick=src.stick;
    trigger=src.trigger;
    state=src.state;
    *live=*src.live;
}

int JoystickEvent::Code() const {
    if (type>=1 && type<=4 && Button(button)) return button;
    if (type==5 && unsigned(stick)<2) return stick+14;
    if (type==6 && unsigned(trigger)<2) return trigger+16;
    return -1;
}

void JoystickEvent::CopyStick(const JoystickEvent& src) {
    (stick?state.right:state.left)=src.stick?src.state.right:src.state.left;
    (stick?state.rawRight:state.rawLeft)=src.stick?src.state.rawRight:src.state.rawLeft;
}

void JoystickEvent::CopyTrigger(const JoystickEvent& src) {
    (trigger?state.rightTrigger:state.leftTrigger)=src.trigger?src.state.rightTrigger:src.state.leftTrigger;
    (trigger?state.rawRightTrigger:state.rawLeftTrigger)=
        src.trigger?src.state.rawRightTrigger:src.state.rawLeftTrigger;
}

bool CJoyEventMapper::Initialize(lua_State* L) {
    for (unsigned i=0;i<names.size();++i) names[i]=gpg::STR_Printf("Unknown%02X",i);
    if (L) Load(L);
    Dump();
    return true;
}

void CJoyEventMapper::Load(lua_State* L) {
    auto labels=Import(L,"/lua/keymap/joyNames.lua");
    if (!LuaIsTable(labels)) return;
    LoadNames(LuaRawField(labels,"joyNames"));
    auto remap=Import(L,"/lua/keymap/defaultJoyMap.lua");
    if (LuaIsTable(remap)) LoadBindings(LuaRawField(remap,"JoystickButtonMap"));
}

void CJoyEventMapper::LoadNames(const LuaObject& table) {
    if (!LuaIsTable(table)) return;
    for (LuaTableIterator it(table);it;++it) {
        auto code=unsigned(gpg::STR_Xtoi(Text(it.Key()).c_str()));
        if (code<names.size()) names[code]=Text(it.Value());
    }
}

void CJoyEventMapper::LoadBindings(const LuaObject& table) {
    if (!LuaIsTable(table)) return;
    for (LuaTableIterator it(table);it;++it) {
        int from=Index(Text(it.Key()));
        int to=Index(Text(LuaRawField(it.Value(),"remapTo")));
        // Keys are unsigned in the original tree. Unknown source names
        // occupy its last entry, and a cross-group binding maps to itself.
        bool match=(Button(from) && Button(to)) || (Stick(from) && Stick(to)) ||
                   (Trigger(from) && Trigger(to));
        bindings[unsigned(from)]=match?to:from;
    }
}

std::string CJoyEventMapper::Name(unsigned code) const {
    return code<names.size()?names[code]:std::string{};
}
int CJoyEventMapper::Index(const std::string& name) const {
    for (unsigned i=0;i<names.size();++i)
        if (!_stricmp(names[i].c_str(),name.c_str())) return int(i);
    return -1;
}

void CJoyEventMapper::Dump() const {
    gpg::LOG_Printf("---=====================---\n");
    gpg::LOG_Printf("Remapped Joystick Bindings:\n");
    for (auto [from,to]:bindings)
        gpg::LOG_Printf(from==unsigned(to)?"%s ==> %s\n":"%s ==> %s (*** non-default ***)\n",
                        Name(from).c_str(),Name(unsigned(to)).c_str());
    gpg::LOG_Printf("---=====================---\n");
}

int CJoyEventMapper::Lookup(int code) const {
    auto found=bindings.find(unsigned(code));
    return found==bindings.end()?-1:found->second;
}
int CJoyEventMapper::Reverse(int code) const {
    for (auto [from,to]:bindings) if (to==code) return int(from);
    return -1;
}
int CJoyEventMapper::MapButton(int button) const {
    int value=Button(button)?Lookup(button):-1;
    return Button(value)?value:button;
}
int CJoyEventMapper::UnmapButton(int button) const {
    int value=Button(button)?Reverse(button):-1;
    return Button(value)?value:button;
}

void CJoyEventMapper::RemapState(JoystickEvent& dst,const JoystickEvent& src) const {
    for (int key:{Pad::A,Pad::LeftShoulder,Pad::RightShoulder}) {
        int value=Lookup(key);
        if (Button(value)) dst.state.buttons[key]=src.state.buttons[value];
    }
    for (int key:{16,17}) {
        int value=Lookup(key);
        if (!Trigger(value)) continue;
        auto& t=key==16?dst.state.leftTrigger:dst.state.rightTrigger;
        auto& raw=key==16?dst.state.rawLeftTrigger:dst.state.rawRightTrigger;
        t=value==16?src.state.leftTrigger:src.state.rightTrigger;
        raw=value==16?src.state.rawLeftTrigger:src.state.rawRightTrigger;
    }
}

JoystickEvent CJoyEventMapper::Remap(JoystickEvent& src) const {
    // Assignment through the destination's state reference refreshes the
    // source snapshot. Unchanged controls retain the earlier snapshot.
    JoystickEvent dst(src.state);
    dst.Assign(src);
    int code=src.Code(),mapped=Lookup(code);
    RemapState(dst,src);
    if (Button(mapped)) {
        dst.button=mapped;
        dst.state.buttons[mapped]=src.state.buttons[code];
    } else if (Stick(mapped)) {
        dst.stick=mapped-14;
        dst.CopyStick(src);
    } else if (Trigger(mapped)) {
        dst.trigger=mapped-16;
        dst.CopyTrigger(src);
    }
    return dst;
}
} // namespace Moho
