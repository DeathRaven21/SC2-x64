#pragma once
#include "ResearchPanel.h"
#include "Console.h"
#include <memory>

namespace Moho {
namespace ui { class ResearchScene; }
// The PC HUD and the keyboard command share one research window. The
// surrounding UI owns the controls, layout, and sound playback.
class ResearchActions {
public:
    ResearchActions(lua_State*,ResearchPanel&,Console* console=nullptr);
    bool Open() const { return mOpen; }
    bool LastPurchase() const { return mPurchase; }
    bool Locked() const;
    void SetLocked(bool);
    bool Toggle();                                                            // 0xbfaf50
    bool Show();
    void Close();
    bool HudOpenResearch(unsigned event);                                      // 0xbe4fe0
    bool CloseResearchMenu(unsigned event);                                    // 0xc02380, PC
    bool AttemptResearch(unsigned event,const std::string& tech);              // 0xc027e0, PC

    bool windowReady=true;                                                    // 0x18f458c
    bool hudBlocked=false;                                                     // 0x18f3d14
    bool viewBlocked=false;                                                    // user view +0x560
    std::function<void(const std::string&)> sound;
private:
    friend class ui::ResearchScene;
    lua_State* mState;
    ResearchPanel& mPanel;
    bool mOpen=false,mPurchase=false;
    std::unique_ptr<CConFunc> mToggle;
};
} // namespace Moho
