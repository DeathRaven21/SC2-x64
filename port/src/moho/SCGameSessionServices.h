#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace Moho {
namespace ui { class Scene;struct Element; }
struct UserFrameServices;
class UserFrameReceiver;
class CSimDriver;
class SessionExit;
struct MatchmakingInbox;

// Session objects are borrowed from the host while a game is active.
struct SCGameSessionServices {
    const UserFrameServices* frames=nullptr;
    std::function<std::string(const char*,const char*)> localize;
    std::function<void(const std::string&)> notice;
    std::function<void(unsigned,const std::string&,std::int64_t)> challenge;
    const UserFrameReceiver* world=nullptr;
    CSimDriver* driver=nullptr;
    MatchmakingInbox* inbox=nullptr;
    bool summaryVisible=false;                                                 // 0x18f77c4
    std::function<void()> showSummary,shutdownVoice,afterSave;
    unsigned disconnectedPlayer=0;                                            // 0x18f409c
    std::function<void(const std::string&)> summaryLine;
    bool syncLog=false;                                                        // /synclog
    SessionExit* sessionExit=nullptr;
    std::function<void()> initializeSummary,populateSummary;
    std::function<void(bool)> toggleSummary;
    std::string* chatLog=nullptr;                                              // 0x18f3360 if 0x18f3348
    ui::Scene* summary=nullptr;                                                // 0x18f77bc
    std::function<void(ui::Element&)> scrollBottom;
    std::function<void(unsigned char,const char*)> sendChat;
};

// Both a fresh game and a restored base manager can present the PC
// summary. The owner supplies dialog and exit bindings for its lifetime.
struct SCGameSessionHost;
void ShowSessionSummary(const SCGameSessionHost&,std::function<void()> onClose);
} // namespace Moho
