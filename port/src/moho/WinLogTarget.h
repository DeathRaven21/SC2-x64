#pragma once
#include "Console.h"
#include "gpg/Log.h"
#include <memory>

namespace Moho {

std::wstring WIN_Format(const char* format,...);                                // 0x524aa0

struct CLogAdditionEvent {
    int type;
    int id=0;
    std::unique_ptr<CLogAdditionEvent> Clone() const;                           // 0x524720
};

struct WinLogRecord {
    enum Kind { Message,Scope } kind;
    unsigned depth;
    int category;
    std::string text;
};

struct WinLogDialog {
    virtual ~WinLogDialog()=default;
    virtual bool Shown() const=0;
    virtual void Show(bool visible)=0;
};

class CWinLogTarget;
struct WinLogTargetHost {
    virtual ~WinLogTargetHost()=default;
    virtual int NewEventType()=0;
    // The GUI owns the window and calls Detach before destroying it.
    virtual WinLogDialog& CreateLogWindow(CWinLogTarget&)=0;
    // Called under the queue lock. Post a copy without dispatching inline.
    virtual void Post(WinLogDialog&,const CLogAdditionEvent&)=0;
};

// OnMessage may run on any thread. Creation, show/hide, draining and
// history access run on the GUI thread. Destroy the dialog before the target.
class CWinLogTarget final : public gpg::LogTarget {
public:
    CWinLogTarget(WinLogTargetHost&,Console&);                                  // 0x524820
    ~CWinLogTarget() override;                                                 // 0x524900
    void OnMessage(int category,const std::string& text,
                   const std::vector<std::string>& context,int previousDepth) override; // 0x527820
    int EventType() const { return mEventType; }
    void Toggle();                                                             // 0x524b80
    void Show(bool);                                                           // 0x527730
    WinLogDialog& EnsureWindow();                                              // 0x527750
    void Detach(WinLogDialog&);                                                // 0x5276a0
    void Drain();                                                              // 0x527a30
    const std::vector<WinLogRecord>& History() const { return mHistory; }
    void ClearHistory(const std::vector<std::string>& activeScopes);            // 0x526370
private:
    WinLogTargetHost& mHost;
    int mEventType;
    WinLogDialog* mWindow=nullptr;
    std::vector<WinLogRecord> mHistory;
    std::mutex mMutex;
    std::vector<WinLogRecord> mPending;
    CConFunc mToggle,mShow;
};

} // namespace Moho
