#include "ConstructionKeys.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UIScene.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui::construction {
namespace {
std::string Text(const LuaObject& item) {
    auto* L=item.State();
    if (!L || !item.Push()) return {};
    const char* value=lua_tostring(L,-1);
    std::string result=value?value:"";
    lua_pop(L,1);
    return result;
}

void SetLabel(Scene& scene,const std::string& key,const std::string& text,bool shown) {
    if (auto* e=scene.Find(key.c_str())) {
        e->style.text=text;
        e->SetVisible(shown);
    }
}
} // namespace

void BuildModeLabels(lua_State* data,lua_State* client,Scene& scene,Scene* top,
                     const char* builder,const SlotNames& slots) {
    LuaObject keys;
    bool active=false;
    if (data && client) {
        // A host without the game UI modules may have only the base VM.
        try {
            keys=LuaImportedField(data,"/lua/ui/game/buildmodedata.lua","buildModeKeys");
            active=LuaImportedPredicate(client,"/lua/ui/game/buildmode.lua","IsInBuildMode");
        } catch (const LuaRuntimeError&) {}
    }
    active=active && builder;
    if (top)
        if (auto* e=top->Find("buildmode_bg")) e->SetVisible(active);
    if (!builder) return;
    for (int i=1;i<=3;++i) SetLabel(scene,"buildmode_tab"+std::to_string(i),"",false);
    for (int i=1;i<=10;++i) SetLabel(scene,"buildmode_slot"+std::to_string(i),"",false);
    if (!LuaIsTable(keys)) return;
    auto mappings=LuaRawField(keys,builder);
    if (!LuaIsTable(mappings)) return;

    for (LuaTableIterator pages(mappings);pages;++pages) {
        const auto number=Text(pages.Key());
        SetLabel(scene,"buildmode_tab"+number,number,active);
        auto* button=scene.Find(("rb_tab_"+number).c_str());
        if (button && !button->checked) continue;
        const auto& choices=button?pages.Value():mappings;
        if (!LuaIsTable(choices)) continue;
        for (unsigned i=0;i<slots.size();++i) {
            if (!slots[i]) continue;
            const auto suffix=std::to_string(i+1);
            auto* slot=scene.Find(("buildbar_slot"+suffix).c_str());
            auto* key=scene.Find(("buildmode_slot"+suffix).c_str());
            if (!slot || !key) continue;
            key->style.text.clear();
            auto name=gpg::STR_ToLower(slots[i]);
            for (LuaTableIterator mapping(choices);mapping;++mapping) {
                if (gpg::STR_ToLower(Text(mapping.Value()).c_str())!=name) continue;
                key->style.text=Text(mapping.Key());
                key->SetVisible(active && slot->visible);
                break;
            }
        }
        if (!button) {
            SetLabel(scene,"buildmode_tab1","",false);
            break;
        }
    }
}
} // namespace Moho::ui::construction
