#pragma once
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/MauiKeyCode.h"
#include "../src/moho/UIKeyMap.h"

namespace stockplay {
// Opening a panel clears world input. Keep the physical modifiers
// for its key binding without restoring movement or camera controls.
class ModalKeys {
    unsigned modifiers=0;
public:
    void Track(UINT type,WPARAM key) {
        if (type==WM_CANCELMODE || type==WM_KILLFOCUS) modifiers=0;
        if (type!=WM_KEYDOWN && type!=WM_KEYUP) return;
        const unsigned mask=key==VK_SHIFT?1u:key==VK_CONTROL?2u:key==VK_MENU?4u:0u;
        if (type==WM_KEYDOWN) modifiers|=mask;
        else modifiers&=~mask;
    }
    // Admit only the caller's binding while the panel owns input. HandleKey
    // retains the PC keyboard focus and repeat checks (0xa36bf0).
    bool Handle(WPARAM key,LPARAM flags,const char* action) const {
        if (key>=256 || key==VK_SHIFT || key==VK_CONTROL || key==VK_MENU) return false;
        Moho::MauiKeyEvent chord{Moho::MET_Char,Moho::KeycodeMSWToMaui(int(key)),int(key),
                                 bool(modifiers&1),bool(modifiers&2),bool(modifiers&4)};
        auto& keys=Moho::UIKeyMap::Get();
        if (!keys.MatchesAction(chord,action)) return false;
        keys.HandleKey(chord,unsigned(flags));
        return true;
    }
};
} // namespace stockplay
