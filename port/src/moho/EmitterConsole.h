#pragma once
#include "Console.h"
#include "EmitterWindow.h"

namespace Moho {
struct SimConsoleContext;

struct EmitterConsoleHost : EmitterEditorHost {
    virtual std::vector<std::string> List(const char* root,const char* mask,bool recurse);
    virtual void ShowEmitter(std::unique_ptr<WEmitterWx>,bool show)=0;
};

class EmitterConsole {
public:
    EmitterConsole(Console&,SimConsoleContext&);
    static EmitterConsole& Get();
    void Attach(ManagedWindows& windows,EmitterConsoleHost& host) { mWindows=&windows;mHost=&host; }
    void Detach() { mHost=nullptr;mWindows=nullptr; }
private:
    SimConsoleContext& mContext;
    ManagedWindows* mWindows=nullptr;
    EmitterConsoleHost* mHost=nullptr;
    CConFunc mCreate,mTrim;
    void Open(const ConsoleArgs&,bool trim);                                    // 0x74c7d0
    void SaveTrimmed(WEmitterWx&,const gpg::Vector3&);                          // 0x74c980
};
} // namespace Moho
