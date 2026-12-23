#pragma once
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/MauiKeyCode.h"
#include "../src/moho/UIKeyMap.h"

namespace stockreplay {
// The observer has no research command. Keep all other mapped actions
// available, including assignments to the original research key.
inline bool IsResearchKey(std::uintptr_t key,bool shift,bool control,bool alt) {
    if (key>=256) return false;
    const Moho::MauiKeyEvent chord{Moho::MET_Char,Moho::KeycodeMSWToMaui(int(key)),int(key),
                                   shift,control,alt};
    return Moho::UIKeyMap::Get().MatchesAction(chord,"ToggleResearchMenu");
}
} // namespace stockreplay
