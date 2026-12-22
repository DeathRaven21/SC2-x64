#include "GameBrowser.h"
#include "Localization.h"
#include "UILabelLines.h"
#include "gpg/ByteString.h"

namespace Moho {
void GameBrowser::Truncated(ui::Element& label,const std::string& value) {
    auto& style=label.style;
    if (!host.width) {
        style.text=value;
        return;
    }
    ui::LabelLines lines;
    int width=int(unsigned(label.rect.x1)-unsigned(label.rect.x0));
    lines.SetText(value,nullptr,true,width,style.wrap,[&](const char* text) {
        return host.width(style.font,text);
    });
    style.text=std::move(lines.text);
}

void GameBrowser::InvalidateRows() {
    if (host.refreshRows) host.refreshRows();
    else Refresh();
}

void GameBrowser::ClearSelection() {
    if (unsigned(selected)<12 && rows[selected].button) Select(*rows[selected].button,false,true);
    selected=-1;
}

void GameBrowser::Refresh() {
    if (!scene) return;
    std::lock_guard lock(mutex);
    ClearSelection();
    List entries;
    Collect(entries);

    auto text=[this](const char* group,const char* key) {
        return host.localize?host.localize(group,key):std::string(key);
    };
    unsigned online=host.onlinePlayers?host.onlinePlayers():0;
    if (playersOnline) {
        playersOnline->SetVisible(false);
        if (online) {
            playersOnline->SetVisible(true);
            playersOnline->style.text=std::to_string(int(online))+" "+text("join_game","playersonline");
        }
    }
    for (auto& row:rows) if (row.button) row.button->SetVisible(false);
    maximum=int(games[0].size());
    friendMaximum=int(games[1].size());
    int scanned=maximum;
    auto victory=[&](const Game& game) {
        auto* value=game.settings.mVictory.c_str();
        if (gpg::ByteString::StartsWithNoCase(value,"demoralization"))
            return text("search_options","Assassination_search");
        if (gpg::ByteString::StartsWithNoCase(value,"domination"))
            return text("search_options","Supremacy_search");
        return LOC(host.state,"<LOC lobui_0128>Infinite War");
    };
    std::size_t position=0;
    auto display=[&](const Game& game,const std::string& type) {
        auto& row=rows[position];
        if (row.button) row.button->SetVisible(true);
        if (row.gameType) row.gameType->style.text=type.c_str();
        if (row.map) row.map->style.text=maps[game.settings.mUnknown48];
        if (row.players) row.players->style.text=std::to_string(game.settings.mUnknown25);
        if (row.name) Truncated(*row.name,game.settings.mUnknown84);
        if (row.lock) row.lock->SetVisible(game.locked);
        row.index=int(position++);
        row.id=game.settings.mUnknown38;
    };
    for (std::size_t i=0;i<entries.size();++i) {
        if (int(i)<scroll || position>=rows.size()) continue;
        auto& entry=entries[i];
        auto type=victory(entry);
        if ((tab==0 && !entry.settings.mUnknown19C) || tab==2) display(entry,type);
    }
    if (tab==1) {
        // Friends are a second pass starting at the first entry regardless
        // of scroll. The menu owns thirteen row controls.
        scanned=friendMaximum;
        for (auto& entry:entries) {
            if (position>=rows.size()) break;
            display(entry,victory(entry));
        }
    }
    if (auto* label=scene->Find("label_status"))
        label->style.text=text("game_browser_menu","servers_scanned")+": "+std::to_string(scanned);
    SetScrollbarRange();
}
} // namespace Moho