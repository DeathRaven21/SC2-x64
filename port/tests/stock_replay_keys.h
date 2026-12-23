#pragma once
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/MauiKeyCode.h"
#include "../src/moho/UIKeyMap.h"

namespace stockreplay {
// The observer has no research menu or unit destruction dialog.
// Filter these actions even after a remap, leaving their old keys free.
inline bool BlocksObserverAction(std::uintptr_t key,bool shift,bool control,bool alt) {
    if (key>=256) return false;
    const Moho::MauiKeyEvent chord{Moho::MET_Char,Moho::KeycodeMSWToMaui(int(key)),int(key),
                                   shift,control,alt};
    const auto& map=Moho::UIKeyMap::Get();
    return map.MatchesAction(chord,"ToggleResearchMenu") ||
           map.MatchesAction(chord,R"cmd(UI_Lua import("/lua/ui/game/confirmunitdestroy.lua").ConfirmUnitDestruction())cmd");
}
} // namespace stockreplay
