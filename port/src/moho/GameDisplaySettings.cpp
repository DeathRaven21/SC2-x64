#include "GameDisplaySettings.h"
#include "GameDisplayModes.h"
#include "D3DDevice.h"
#include "Resolution.h"
#include "UserOptions.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr auto off="<LOC _Off>Off";
constexpr auto low="<LOC _Low>Low";
constexpr auto medium="<LOC _Medium>Medium";
constexpr auto high="<LOC _High>High";

// optionslogic.SetCustomData receives a {states={...}} table and an
// independent default key. Keep numeric keys as numbers in the user VM.
class Choices {
    lua_State* L;
    int top,index=0;
    void Push(int key) { lua_pushinteger(L,key); }
    void Push(const char* key) { lua_pushstring(L,key); }
public:
    explicit Choices(lua_State* user):L(user),top(lua_gettop(user)) {
        lua_newtable(L);
        lua_newtable(L);
    }
    Choices(const Choices&)=delete;
    ~Choices() { lua_settop(L,top); }
    template<class Key> void Add(const char* text,Key key) {
        lua_createtable(L,0,2);
        lua_pushstring(L,text);
        lua_setfield(L,-2,"text");
        Push(key);
        lua_setfield(L,-2,"key");
        lua_rawseti(L,-2,++index);
    }
    template<class Key> void Publish(const char* name,Key fallback) {
        lua_setfield(L,-2,"states");
        Push(fallback);
        SetCustomOptionData(name,LuaObject(L,-2),LuaObject(L,-1));
    }
};

void Fidelity(lua_State* user) {                                                 // 0xca0170
    Choices choices(user);
    choices.Add(low,0);
    choices.Add(medium,1);
    if (CD3DDevice::graphicsFidelitySupported>1) choices.Add(high,2);
    choices.Publish("fidelity",1);
}

void Shadows(lua_State* user) {                                                  // 0xca0520
    Choices choices(user);
    choices.Add(off,0);
    int supported=CD3DDevice::shadowFidelitySupported;
    if (supported>=1) choices.Add(low,1);
    if (supported>=2) choices.Add(medium,2);
    if (supported>=3) choices.Add(high,3);
    choices.Publish("shadow_quality",1);
}

void Antialiasing(lua_State* user,const GameDisplayHost::Context& context) {     // 0xca0980
    Choices choices(user);
    choices.Add("<LOC OPTIONS_0029>Off",0);
    if (!context.heads.empty()) for (const auto& sample:context.heads.front().samples)
        choices.Add(sample.description.c_str(),int((sample.type<<5)|sample.quality));
    choices.Publish("antialiasing",0);
}

void Water(lua_State* user) {                                                    // 0xca0d40
    Choices choices(user);
    int supported=CD3DDevice::waterFidelitySupported;
    if (supported>=1) choices.Add(low,1);
    if (supported>=2) choices.Add(medium,2);
    if (supported>=3) choices.Add(high,3);
    choices.Publish("water_fidelity",2);
}
} // namespace

void GameDisplaySettings::Attach(gpg::gal::Renderer& renderer,CD3DDevice& device) {
    modes=[&renderer](unsigned head,Modes& out) { renderer.GetDisplayModes(head,out); };
    adapterClass=[&device] { return device.AdapterClass(0); };
}

void GameDisplaySettings::Adapter(lua_State* user,unsigned head,bool windowed,bool allowed) const {
    auto name=head?"secondary_adapter":"primary_adapter";
    Choices choices(user);
    if (!allowed) {
        choices.Add("<LOC _Command_Line_Override>Command Line Override","overridden");
        choices.Publish(name,"overridden");
        return;
    }
    if (!head) choices.Add("<LOC _Windowed>Windowed","windowed");
    else choices.Add("<LOC _Disabled>Disabled","disabled");
    if (!head || !windowed) {
        // The ordered set tracks duplicates. The visible list retains the
        // renderer's first occurrence of each width, height and refresh.
        display::ModeSet seen;
        Modes values;
        if (modes) modes(head,values);
        for (auto mode:values) {
            if (int(mode.width)<1024 || int(mode.height)<768) continue;
            if (!display::AddMode(seen,mode)) continue;
            Resolution resolution(mode);
            choices.Add(resolution.Label().c_str(),resolution.Value().c_str());
        }
    }
    choices.Publish(name,head?"disabled":"1024,768,60");
}

void GameDisplaySettings::Presets(lua_State* user,const GameDisplayHost::Context& context) const {
    Choices choices(user);
    choices.Add(low,0);
    choices.Add(medium,1);
    if (CD3DDevice::graphicsFidelitySupported>1) choices.Add(high,2);
    if (int(context.pixelProfile)>8) choices.Add("<LOC _Ultra>Ultra",3);
    int preferred=adapterClass?int(adapterClass()):1;
    choices.Add("<LOC _Custom>Custom",4);
    choices.Publish("fidelity_presets",preferred<=CD3DDevice::graphicsFidelitySupported?preferred:1);
}

void GameDisplaySettings::Filtering(lua_State* user) const {
    unsigned maximum=maxAnisotropy?maxAnisotropy():1;
    Choices choices(user);
    choices.Add(off,1);
    if (maximum>=2) choices.Add("2",2);
    if (maximum>=4) choices.Add("4",4);
    if (maximum>=8) choices.Add("8",8);
    if (maximum>=16) choices.Add("16",16);
    choices.Publish("anisotropic_filtering",1);
}

void GameDisplaySettings::RegisterSecondary(const GameDisplayHost& display,bool windowed,bool allowAdapters) const {
    if (!display.user || !display.context) return;
    display.context();
    Adapter(display.user,1,windowed,allowAdapters);
}

void GameDisplaySettings::Register(const GameDisplayHost& display,bool windowed,bool allowAdapters) const {
    auto* user=display.user;
    if (!user || !display.context) return;
    // Each registration obtains the then-current context. A previous call
    // into optionslogic may have changed the selected device.
    display.context();
    Adapter(user,0,windowed,allowAdapters);
    RegisterSecondary(display,windowed,allowAdapters);
    Presets(user,display.context());
    display.context();
    Fidelity(user);
    display.context();
    Shadows(user);
    Antialiasing(user,display.context());
    display.context();
    Water(user);
    Filtering(user);
}
} // namespace Moho
