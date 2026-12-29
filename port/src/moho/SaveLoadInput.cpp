#include "SaveLoadInput.h"
#include "Localization.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "Path.h"
#include "UISceneEdit.h"
#include "UISceneNavigation.h"
#include "gpg/Hash.h"
#include "gpg/Str.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string Read(const LuaObject& table,const char* key) {
    if (!LuaIsTable(table)) return {};
    auto field=LuaRawField(table,key);
    if (!field.Push()) return {};
    auto* text=LuaArgument(field.State(),-1).ToString();
    std::string result=text?text:"";
    lua_pop(field.State(),1);
    return result;
}
}

std::string SaveLoadInput::Suggest() const {
    if (!scenario) return "Save";
    auto info=scenario();
    auto* L=info.State();
    if (!L) return "Save";
    auto description=Read(info,"description");
    auto path=gpg::STR_Printf("/maps/%s/%s_OpStrings.lua",description.c_str(),description.c_str());
    auto result=LuaImport(L,path.c_str());
    if (!result.Push()) return "Save";
    LuaObject strings(L,-1);
    lua_pop(L,1);
    if (LuaIsNil(strings)) return "Save";
    auto date=files.Date("");
    auto operation=LOC(L,Read(strings,"OPERATION_NAME").c_str());
    menu.name=operation+" - "+date;
    return "<"+menu.name+">";
}

std::string SaveLoadInput::Key(bool existingOnly) const {
    if (!menu.selection || !menu.scene) return {};
    auto key=gpg::STR_Printf("key0%d",int(unsigned(menu.selection->selectionIndex)+1));
    auto* label=menu.scene->Find(key.c_str());
    if (!label || (existingOnly && !menu.HasSelection())) return {};
    return label->style.text;
}

void SaveLoadInput::Save() const {
    if (!menu.selection) return;
    std::string name;
    if (unsigned(menu.selection->selectionIndex)+unsigned(menu.first)==0) {
        if (!scenario) return;
        auto description=Read(scenario(),"description");
        if (description.size()<3) return;
        auto hash=gpg::HashBytes(menu.name.data(),unsigned(menu.name.size()));
        name=description.substr(description.size()-3,3)+std::to_string(int(hash));
    } else name=PATH_FileName(Key(false).c_str(),true);
    if (save) save(name);
    menu.ResetSelection();
}

void SaveLoadInput::Load() const {
    if (menu.HasSelection() && load) load(Key(true));
}

void SaveLoadInput::Delete() const {
    if (!menu.HasSelection()) return;
    if (erase) erase(Key(false));
    menu.ResetSelection();
}

void SaveLoadInput::UpdateErase() const {
    if (!canErase || !menu.scene) return;
    auto& list=menu.list;
    bool enabled=list.selected<0 || list.items.empty() ||
                 (unsigned(list.selected)<list.items.size() && canErase(list.items[list.selected]));
    if (auto* button=menu.scene->Find("b_02")) button->enabled=enabled;
    if (auto* label=menu.scene->Find("label_b02"))
        label->style.color=enabled?0xffffffffu:0xff8699abu;
}

void SaveLoadInput::Analog(const MauiEvent& event) const {
    if (event.type!=MET_JoystickAnalogMotion || event.axis!=EMJA_LeftThumbstick ||
        std::abs(int(event.joystickY))<=0x1ea9 || !menu.selection) return;
    auto* next=ui::Navigate(menu.selection,7,event.sampleX,event.sampleY,90.f,2,false);
    if (next!=menu.selection) {
        if (next && next->visible) menu.Select(next);
        return;
    }
    if (next->name=="selection01") {
        if (!menu.first) return;
        --menu.first;
    } else {
        if (menu.first>=menu.total-9) return;
        ++menu.first;
    }
    menu.Refresh();
}

void SaveLoadInput::Button(const MauiEvent& event) const {
    if (event.type!=MET_JoystickButtonRelease) return;
    if (event.button==EMJB_B) menu.Activate(false);
    else if (event.button==EMJB_X) Delete();
    else if (event.button==EMJB_A) {
        if (menu.mode==0) Save();
        else Load();
    }
}

bool SaveLoadInput::Dispatch(SaveLoadAction action,const MauiEvent& event) const {
    auto* scene=menu.scene;
    if (!scene) return true;
    if (action==SaveLoadAction::Analog) Analog(event);
    else if (action==SaveLoadAction::Button) Button(event);
    else {
        auto& list=menu.list;
        auto selected=[&]() -> std::string {
            return unsigned(list.selected)<list.items.size()?list.items[list.selected]:std::string{};
        };
        if (action==SaveLoadAction::Select) {
            if (list.selected!=-1)
                if (auto* edit=scene->Find("edit_name")) ui::EditBox(*edit).SetText(selected());
            UpdateErase();
        } else if (event.keyCode==1) {
            if (action==SaveLoadAction::Accept) {
                if (!menu.mode) {
                    if (auto* edit=scene->Find("edit_name");edit && save) save(edit->style.text);
                } else if (list.selected!=-1 && load) load(selected());
            } else if (action==SaveLoadAction::Delete) {
                if (list.selected!=-1 && erase) erase(selected());
            } else if (action==SaveLoadAction::Close) menu.Activate(false);
        }
    }
    return true;
}
} // namespace Moho
