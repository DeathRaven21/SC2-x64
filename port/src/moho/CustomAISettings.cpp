#include "CustomAIMenu.h"
#include "GameSessionManager.h"
#include "UIStatusBar.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho::UICustomAI {
bool ReadSlot(const GameSessionManager& session,int slot,GSMPlayerData& out) {
    GSMGameData game;
    session.ReadGame(game);
    // A saved multimap key can differ from the slot in the player record.
    for (const auto& player:game.mPlayers) {
        if (player.second.mUnknown28==slot) {
            out=player.second;
            return true;
        }
    }
    return false;
}

void Menu::LoadPlayer(const GSMPlayerData& player) {
    if (!player.mUnknown94.empty()) {
        LoadSettings(player.mUnknown94);
        return;
    }
    for (int n=1;n<=4;++n) {
        auto level=ECustomAIDiff(n);
        if (player.mDifficulty==DifficultyName(level)) {
            LoadDefinitions(level);
            return;
        }
    }
}

void Menu::LoadSettings(STIStringMap values) {
    LoadDefinitions(ECAID_Easy);
    for (const auto& [control,base]:index.elements) {
        if (base->type==ECAIT_Selection) {
            auto& item=static_cast<AIOption<OptionSelection>&>(*base);
            auto& selection=item.value;
            int i=selection.FindValue(values[item.key]);
            // The last profile key has no corresponding menu entry.
            if (item.key=="aitype" && i==int(selection.values.size())-1)
                selection.selected=item.changed;
            else if (i>=0 && unsigned(i)<selection.names.size())
                selection.Select(selection.names[i]);
            else continue;
            item.controls->value->style.text=selection.selected;
        } else if (base->type==ECAIT_Range) {
            auto& item=static_cast<AIOption<OptionRanges>&>(*base);
            auto pos=values.find(item.key);
            if (pos==values.end()) continue;
            auto& range=item.value;
            const double parsed=std::atof(pos->second.c_str());
            const float value=float(parsed);
            ui::UIStatusBar bar;
            bar.SetValue((value-range.minimum)/(range.maximum-range.minimum));
            item.controls->bar->style.fill=bar.fill;
            if (parsed<=range.maximum && value>=range.minimum) range.value=value;
            item.controls->value->style.text=gpg::STR_Printf("%.0f%%",double(range.value)*100.);
        }
    }
}
} // namespace Moho::UICustomAI