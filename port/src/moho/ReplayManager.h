#pragma once
#include "ReplayFiles.h"
#include "ReplayMenu.h"
#include "ReplaySession.h"
#include "UIDialog.h"

namespace Moho {
// The menu and the global frontend dialog both keep callbacks. The manager
// borrows their services and invalidates outstanding responses at teardown.
class ReplayManager {
    ReplayMenu& menu;
    lua_State* state;
    SpecialFileServices& storage;
    SessionLaunchQueue& queue;
    std::shared_ptr<int> lifetime=std::make_shared<int>(0);

    std::string Text(const char* group,const char* key) const;
    bool Exists(const std::string&) const;
    void Notice(const std::string&,const std::string&,bool close=false);
    void Confirm(const char* key,void (ReplayManager::*)());
    void Copy();                                                              // 0xc8b850
    void Erase();                                                             // 0xc8ae10
public:
    ReplayManager(ReplayMenu&,lua_State*,SpecialFileServices&,SessionLaunchQueue&,ReplayFiles::Account={});
    ReplayManager(const ReplayManager&)=delete;
    ReplayManager& operator=(const ReplayManager&)=delete;
    ReplayFiles files;
    ReplayOpener open;
    std::function<void(const DialogRequest&)> showDialog;
    std::function<void()> closeDialog;
    void Bind();
    void Bind(UIDialog&);
    void Save(const std::string& name);                                       // 0xc8a1b0
    void Load(const std::string& name);                                       // 0xc8a8a0
    void Delete(const std::string& name);                                     // 0xc8aca0
    void SaveFinished(bool);                                                  // 0xc8c0c0
};
} // namespace Moho
