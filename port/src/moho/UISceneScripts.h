#pragma once
#include "LuaObject.h"
#include <functional>
#include <map>
#include <string>

namespace Moho::ui {
struct SceneScriptHost {
    lua_State* state=nullptr;
    std::function<bool(const char*)> exists;
    std::function<bool(lua_State*,const char*,const LuaReference*)> script;
    std::function<void()> loadFonts,installActions;
};

class SceneFonts {
public:
    struct Font { std::string family;int size; };
    bool Load(const SceneScriptHost&);                                         // 0xb284f0
    const Font* Find(const char* name) const;                                  // 0xb279c0
    std::size_t Size() const { return fonts.size(); }
    void Clear() { fonts.clear(); }
private:
    std::map<std::string,Font,std::less<>> fonts;                              // 0x18f24cc
};

// Script tables retain their Lua state. Clear or destroy these references
// before closing the user VM. Missing files do not replace prior tables.
class SceneScripts {
    LuaObject strings,colors;                                                 // 0x18f24d8, 0x18f24ec
public:
    SceneFonts fonts;
    void Initialize(const SceneScriptHost&);                                   // 0xb26290
    std::string Text(const char* key,const char* group=nullptr) const;         // 0xb27a70
    unsigned Color(const char* key) const;                                     // 0xb27c40
    void Clear() { strings.Release();colors.Release();fonts.Clear(); }
};
} // namespace Moho::ui