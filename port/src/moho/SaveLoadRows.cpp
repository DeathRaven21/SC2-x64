#include "SaveLoadRows.h"
#include "Path.h"
#include "UISceneButton.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
void SaveLoadMenu::Select(ui::Element* target) {
    if (selection) ui::SetButtonState(*selection,0,host.refresh);
    selection=target;
    if (selection) ui::SetButtonState(*selection,1,host.refresh);
}

void SaveLoadRows::operator()(SaveLoadMenu& menu) const {
    auto* scene=menu.scene;
    if (!scene) return;
    SpecialFileIndex index;
    std::string root,extension;
    files.Enumerate(menu.campaign,index,root,extension);
    auto& list=menu.list;
    auto& host=menu.host;
    auto find=[scene](const char* format,int row) {
        auto key=gpg::STR_Printf(format,row);
        return scene->Find(key.c_str());
    };
    auto text=[&](ui::Element* label,const std::string& value) {
        if (!label) return;
        if (host.setText) host.setText(*label,value);
        else label->style.text=value;
    };
    auto highlight=[&](ui::Element& button) {
        bool selected=menu.selection && button.selectionIndex==menu.selection->selectionIndex;
        ui::SetButtonState(button,selected?1:0,host.refresh);
    };

    list.element=scene->Find("lb_manager");
    if (!host.controller) list.Clear();
    else for (int row=1;row<=9;++row) {
        if (auto* button=find("selection0%d",row)) {
            button->SetVisible(false);
            button->userData=-1;
        }
    }
    menu.total=0;
    if (host.controller && !menu.mode) {
        if (auto* button=find("selection0%d",1)) {
            button->SetVisible(true);
            auto* key=find("key0%d",1);
            text(key,suggest?suggest():"Save");
            if (key && color) key->style.color=color("save_active");
            text(find("value0%d",1),"");
            highlight(*button);
            button->userData=-1;
        }
        ++menu.total;
    }

    // Account and local branches both visit the last filename first.
    auto id=files.account?files.account():std::nullopt;
    if (id) {
        auto entry=index.find(*id);
        if (entry!=index.end()) {
            const auto& names=entry->second;
            for (auto it=names.rbegin();it!=names.rend();++it) {
                if (!files.Matches(*it,menu.campaign)) continue;
                list.Append(PATH_FileName(it->c_str(),true).c_str());
                ++menu.total;
            }
        }
    }

    auto profile=gpg::STR_ToLower(files.Profile().c_str());
    for (auto& entry:index) {
        if (gpg::STR_ToLower(entry.first.c_str())!=profile) continue;
        for (auto it=entry.second.rbegin();it!=entry.second.rend();++it) {
            if (!files.Matches(*it,menu.campaign)) continue;
            auto name=PATH_FileName(it->c_str(),true);
            if (!host.controller) {
                int row=0;
                while (row<menu.total && _stricmp(list.items[row].c_str(),name.c_str())) ++row;
                if (row<menu.total) continue;
                list.Append(name.c_str());
            } else if (menu.total>=menu.first && unsigned(menu.total)-unsigned(menu.first)<9) {
                int row=menu.total-menu.first+1;
                if (auto* button=find("selection0%d",row)) {
                    text(find("key0%d",row),name);
                    auto* value=find("value0%d",row);
                    text(value,files.Date(files.Path(name,menu.campaign)));
                    button->SetVisible(true);
                    highlight(*button);
                }
            }
            ++menu.total;
        }
        break;
    }
    if (!host.controller) return;
    for (auto* key:{"faction02","color03","value02_right"})
        if (auto* e=scene->Find(key)) e->SetVisible(false);
    for (int row=1;row<=9;++row)
        for (auto* key:{"sel0%d_arrow_l","sel0%d_arrow_r","checkbox0%d","check0%d"})
            if (auto* e=find(key,row)) e->SetVisible(false);
}
} // namespace Moho
