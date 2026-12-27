#pragma once
#include "SaveLoadInput.h"
#include "UIDialog.h"
#include <memory>

namespace Moho {
class SavedGameSession;
struct SavedGameRequests;

// The front-end and pause menu borrow the same manager. Save requests and
// the global dialog can outlive it, including across a session transition.
class SaveLoadManager {
    SaveLoadMenu& menu;
    lua_State* state;
    SpecialFileServices& storage;
    std::shared_ptr<int> lifetime=std::make_shared<int>(0);

    std::string Text(const char*) const;
    bool Exists(const std::string&) const;
    void Notice(const std::string&,const std::string&,bool acknowledge=false);
    void Erase();                                                             // 0xc8e0a0
    void RequestSave();                                                       // 0xc90650
public:
    SaveLoadManager(SaveLoadMenu&,lua_State*,SpecialFileServices&,SaveLoadFiles::Account={});
    SaveLoadManager(const SaveLoadManager&)=delete;
    SaveLoadManager& operator=(const SaveLoadManager&)=delete;
    SaveLoadFiles files;
    SaveLoadInput input;
    bool* loadingSave=nullptr;                                                     // 0x18f3b2c
    std::function<unsigned(const char*)> color;
    std::function<void(const DialogRequest&)> showDialog;
    std::function<void()> closeDialog;
    std::function<void(bool)> syncStats;
    std::function<bool(const std::string&)> save;
    std::function<bool(const std::string&,std::string&,std::string&)> load;
    void Bind();
    void Bind(UIDialog&,SavedGameSession&,SavedGameRequests* requests=nullptr);
    // Local slots use a separate file backend but share the PC dialogs.
    void Confirm(bool overwrite,std::function<void()> confirmed={});
    void ShowSaving();
    void ShowLoading();
    void Save(const std::string& name);                                         // 0xc8cb90
    void Load(const std::string& name);                                         // 0xc8d9d0
    void Delete(const std::string& name);                                       // 0xc8de90
    void Continue();                                                           // 0xc8f6a0
    void SaveFinished(bool success);                                            // 0xc90d70
};
} // namespace Moho
