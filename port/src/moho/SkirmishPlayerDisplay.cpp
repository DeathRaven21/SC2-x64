#include "SkirmishPlayerMenu.h"
#include "SkirmishMenu.h"
#include "LuaTable.h"
#include "UISceneButton.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
void SkirmishPlayerMenu::Display() {
    if (host.display) return host.display();
    if (!menu || !selected) return;
    auto find=[&](const char* pattern,int row) {
        return menu->Find(gpg::STR_Printf(pattern,row).c_str());
    };
    auto localize=[&](const char* key) {
        return host.localize?host.localize("skirmish_player_options",key):std::string(key);
    };
    auto label=[&](const char* name,const std::string& text) {
        if (auto* e=menu->Find(name)) e->style.text=text;
    };
    auto show=[&](int row,const char* title) {
        if (auto* e=find("selection0%d",row)) {
            e->SetVisible(true);
            ui::SetButtonState(*e,e->selectionIndex==selected->selectionIndex,host.refresh);
        }
        if (auto* key=find("key0%d",row)) key->style.text=localize(title);
    };
    auto texture=[&](ui::Element& item,const char* path) {
        auto* lobby=host.skirmish?&host.skirmish->host:nullptr;
        item.style.image.SetTexture(item,lobby?lobby->device:nullptr,path,lobby?lobby->textures:nullptr);
    };
    for (int i=1;i<=9;++i) if (auto* row=find("selection0%d",i)) row->SetVisible(false);
    label("label_title",player.mUnknown40.c_str());
    show(1,"option_team");
    label("value01",player.mUnknown24==-1?"-":gpg::STR_Printf("%d",player.mUnknown24));

    show(2,"option_faction");
    auto* icon=menu->Find("faction02");
    if (icon) icon->SetVisible(true);
    if (auto* e=menu->Find("value02")) e->SetVisible(false);
    constexpr const char* factions[]{"faction_uef","faction_cybran","faction_illuminate","faction_random"};
    const int faction=player.mUnknown34?3:player.mUnknown29;
    if (player.mUnknown34 || faction<3) {
        label("value02_right",localize(factions[faction]));
        auto path=gpg::STR_Printf("/textures/ui/common/360/hd/skirmish/%s.dds",factions[faction]);
        if (icon) texture(*icon,path.c_str());
    } else if (faction==255) {
        label("value02_right",localize("faction_observer"));
        if (icon) icon->SetVisible(false);
    }

    show(3,"option_color");
    auto* color=menu->Find("color03");
    if (color) color->SetVisible(true);
    if (auto* e=menu->Find("value03")) e->SetVisible(false);
    if (color && host.skirmish) {
        auto& lobby=host.skirmish->host;
        auto colors=UICustomAI::ReadFactionColors(lobby.lua,player.mUnknown29,lobby.reader);
        int index=0;
        for (LuaTableIterator it(colors);it;++it,++index) {
            if (index!=player.mUnknown20) continue;
            auto path=LuaRawField(it.Value(),"ui_flag");
            if (path.Push()) {
                texture(*color,lua_tostring(path.State(),-1));
                lua_pop(path.State(),1);
            }
            color->userData=index;
        }
    }

    if (!player.mUnknown2A) {
        show(4,"option_ai");
        auto* catalog=host.skirmish?host.skirmish->host.catalog:nullptr;
        if (player.mDifficulty.empty()) label("value04",localize("ai_none"));
        else if (catalog) label("value04",catalog->AIName(player.mDifficulty.c_str()));
    }
    for (int i=1;i<=9;++i) {
        // The final lookup at 0xc86d61 uses the incomplete "selection0%"
        // format. All numbered arrows are hidden before Select uses the
        // packed selection index, which can differ from the row number.
        if (auto* e=find("sel0%d_arrow_l",i)) e->SetVisible(false);
        if (auto* e=find("sel0%d_arrow_r",i)) e->SetVisible(false);
        if (auto* e=find("checkbox0%d",i)) e->SetVisible(false);
        if (auto* e=find("check0%d",i)) e->SetVisible(false);
    }
    Select(selected);
}
} // namespace Moho
