#include "WinLogTarget.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstdarg>

namespace Moho {

std::wstring WIN_Format(const char* format,...) {
    va_list args;
    va_start(args,format);
    auto text=gpg::STR_VPrintf(format,args);
    va_end(args);
    return gpg::STR_Utf8ToWide(text.c_str());
}

std::unique_ptr<CLogAdditionEvent> CLogAdditionEvent::Clone() const {
    return std::make_unique<CLogAdditionEvent>(*this);
}

CWinLogTarget::CWinLogTarget(WinLogTargetHost& host,Console& console)
    : mHost(host),mEventType(host.NewEventType()),
      mToggle(console,"WIN_ToggleLogDialog","Show/hide log dialog box",
              [this](const ConsoleArgs&) { Toggle(); }),
      mShow(console,"WIN_ShowLogDialog","Explicit show/hide log dialog box",
            [this](const ConsoleArgs& args) {
                if (args.size()>=2) Show(args[1]=="true");
            }) {
    if (auto* log=gpg::GetLogBuffer()) log->AddTarget(this);
}

CWinLogTarget::~CWinLogTarget() {
    if (mNode) gpg::GetLogBuffer()->RemoveTarget(this);
}

void CWinLogTarget::OnMessage(int category,const std::string& text,
                              const std::vector<std::string>& context,int previousDepth) {
    std::lock_guard lock(mMutex);
    for (unsigned i=unsigned(previousDepth);i<context.size();++i)
        mPending.push_back({WinLogRecord::Scope,i,category,context[i]});
    mPending.push_back({WinLogRecord::Message,unsigned(context.size()),category,text});
    if (mWindow) mHost.Post(*mWindow,{mEventType});
}

void CWinLogTarget::Toggle() {
    auto& dialog=EnsureWindow();
    dialog.Show(!dialog.Shown());
}
void CWinLogTarget::Show(bool value) { EnsureWindow().Show(value); }

WinLogDialog& CWinLogTarget::EnsureWindow() {
    if (!mWindow) {
        auto& dialog=mHost.CreateLogWindow(*this);
        std::lock_guard lock(mMutex);
        mWindow=&dialog;
    }
    return *mWindow;
}

void CWinLogTarget::Detach(WinLogDialog& dialog) {
    std::lock_guard lock(mMutex);
    if (mWindow==&dialog) mWindow=nullptr;
}

void CWinLogTarget::Drain() {
    std::lock_guard lock(mMutex);
    // The original evicts a whole incoming batch's worth of old records.
    // An oversized incoming batch is never truncated.
    if (mHistory.size()+mPending.size()>10000) {
        auto remove=std::min(mHistory.size(),mPending.size());
        mHistory.erase(mHistory.begin(),mHistory.begin()+remove);
    }
    mHistory.insert(mHistory.end(),mPending.begin(),mPending.end());
    mPending.clear();
}

void CWinLogTarget::ClearHistory(const std::vector<std::string>& activeScopes) {
    mHistory.clear();
    for (unsigned i=0;i<activeScopes.size();++i)
        mHistory.push_back({WinLogRecord::Scope,i,1,activeScopes[i]});
}

} // namespace Moho
