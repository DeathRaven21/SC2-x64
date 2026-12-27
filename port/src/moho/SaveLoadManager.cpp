#include "SaveLoadManager.h"
#include "Localization.h"
#include "SaveLoadRows.h"
#include "SavedGameRequests.h"
#include "SavedGameSession.h"
#include "UIFileValidation.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <utility>

namespace Moho {
namespace {
void Acknowledge() {}                                                          // 0xc90d60
}

SaveLoadManager::SaveLoadManager(SaveLoadMenu& owner,lua_State* L,SpecialFileServices& services,
                                 SaveLoadFiles::Account account)
    : menu(owner),state(L),storage(services),files(L,services,std::move(account)),
      input{menu,files,{},{},{},{}} {}

void SaveLoadManager::Bind() {
    std::weak_ptr<int> valid=lifetime;
    menu.host.refreshList=[this,valid](SaveLoadMenu& owner) {
        if (!valid.expired()) SaveLoadRows{files,[this] { return input.Suggest(); },color}(owner);
    };
    input.save=[this,valid](const std::string& name) { if (!valid.expired()) Save(name); };
    input.load=[this,valid](const std::string& name) { if (!valid.expired()) Load(name); };
    input.erase=[this,valid](const std::string& name) { if (!valid.expired()) Delete(name); };
}

void SaveLoadManager::Bind(UIDialog& dialog,SavedGameSession& session,SavedGameRequests* requests) {
    showDialog=[&dialog](const DialogRequest& request) { dialog.Show(request); };
    closeDialog=[&dialog] { dialog.SetVisible(false); };
    load=[&session,L=state](const std::string& path,std::string& error,std::string& detail) {
        return session.Launch(path,L,error,detail);
    };
    if (requests) {
        std::weak_ptr<int> valid=lifetime;
        requests->completed=[this,valid](const SimSaveResult& result) {
            if (!valid.expired()) SaveFinished(result.success);
        };
        save=[requests,L=state](const std::string& path) { return requests->Save(L,path); };
    } else save={};
    Bind();
}

std::string SaveLoadManager::Text(const char* key) const {
    return menu.host.localize?menu.host.localize("save_load_menu",key):key;
}

bool SaveLoadManager::Exists(const std::string& path) const {
    DiskFileInfo info{};
    return files.Stat(path,info);
}

void SaveLoadManager::Notice(const std::string& text,const std::string& ok,bool acknowledge) {
    if (!showDialog) return;
    DialogRequest request;
    request.pause=true;
    request.text=text.c_str();
    request.labels[0]=ok.c_str();
    if (acknowledge) request.callbacks[0]=Acknowledge;
    showDialog(request);
}

void SaveLoadManager::Confirm(bool overwrite,std::function<void()> confirmed) {
    std::string text;
    if (!overwrite) text=Text(menu.host.controller?"confirm_x360_delete":"confirm_delete");
    auto no=LOC_Fallback(LOC(state,"<LOC _No>No"));
    auto yes=LOC_Fallback(LOC(state,"<LOC _Yes>Yes"));
    if (overwrite) text=Text("overwrite_save");
    text=LOC_Fallback(text);
    auto action=overwrite?&SaveLoadManager::RequestSave:&SaveLoadManager::Erase;
    if (!showDialog) return;
    DialogRequest request;
    request.pause=true;
    request.text=text.c_str();
    request.labels={yes.c_str(),no.c_str()};
    std::weak_ptr<int> valid=lifetime;
    // The shared dialog can keep both callbacks after dismissal. Consume
    // the pending action on either reply and never run it twice.
    if (!confirmed) confirmed=[this,action] { (this->*action)(); };
    auto pending=std::make_shared<std::function<void()>>(std::move(confirmed));
    request.callbacks[0]=[valid,pending] {                                     // 0xc90d40, 0xc90d50
        auto perform=std::exchange(*pending,{});
        if (perform && !valid.expired()) perform();
    };
    request.callbacks[1]=[pending] { *pending={}; };
    showDialog(request);
}

void SaveLoadManager::Save(const std::string& name) {
    auto warning=FilenameValidationMessage(state,name);
    gpg::LOG_Printf("Save name: %s",name.c_str());
    if (!warning.empty()) {
        auto ok=LOC(state,"<LOC _Ok>OK");
        ok=LOC(state,ok.c_str());
        Notice(LOC(state,warning.c_str()),ok);
        return;
    }
    menu.pending=files.Path(name,menu.campaign);
    gpg::LOG_Printf("Save filename: %s",menu.pending.c_str());
    if (Exists(files.Path(name,menu.campaign,true)) || Exists(menu.pending))
        Confirm(true);
    else RequestSave();
}

void SaveLoadManager::ShowLoading() {
    if (showDialog) {
        auto text=LOC_Fallback(Text("loading"));
        DialogRequest request;
        request.pause=true;
        request.text=text.c_str();
        showDialog(request);
    }
}

void SaveLoadManager::Load(const std::string& name) {
    ShowLoading();
    auto path=files.Path(name,menu.campaign);
    if (!Exists(path)) path=files.Path(name,menu.campaign,true);
    std::string error,detail;
    if (!load || !load(path,error,detail)) {
        auto format=Text(error.c_str());
        if (format!=error) {
            auto ok=LOC(state,"<LOC _Ok>OK");
            Notice(gpg::STR_Printf(format.c_str(),name.c_str(),detail.c_str()),ok);
        }
        return;
    }
    if (loadingSave) *loadingSave=true;
    if (closeDialog) closeDialog();
    if (menu.host.focus) menu.host.focus(nullptr);
    menu.Activate(false);
}

void SaveLoadManager::Delete(const std::string& name) {
    menu.pending=name;
    Confirm(false);
}

void SaveLoadManager::Erase() {
    if (storage.remove) {
        DISK_RequestDelete(files.Path(menu.pending,menu.campaign,true).c_str(),storage.remove);
        DISK_RequestDelete(files.Path(menu.pending,menu.campaign).c_str(),storage.remove);
    }
    menu.pending.clear();
    menu.Refresh();
}

void SaveLoadManager::Continue() {
    menu.campaign=true;
    auto name=files.Latest(true);
    if (name.empty()) {
        auto ok=menu.host.localize?menu.host.localize(nullptr,"dialog_ok"):"dialog_ok";
        Notice(Text("no_saves"),ok);
        return;
    }
    Load(name);
    if (menu.host.focus) menu.host.focus(nullptr);
}

void SaveLoadManager::ShowSaving() {
    menu.Activate(false);
    if (showDialog) {
        auto text=LOC_Fallback(Text("saving"));
        DialogRequest request;
        request.pause=true;
        request.waiting=true;
        request.text=text.c_str();
        showDialog(request);
    }
}

void SaveLoadManager::RequestSave() {
    ShowSaving();
    if (!save || !save(menu.pending)) {
        if (closeDialog) closeDialog();
        auto ok=LOC(state,"<LOC _Ok>OK");
        Notice(gpg::STR_Printf(Text("save_failed").c_str(),menu.name.c_str()),ok,true);
    }
    if (syncStats) syncStats(true);
}

void SaveLoadManager::SaveFinished(bool success) {
    if (success) {
        if (closeDialog) closeDialog();
        return;
    }
    auto text=gpg::STR_Printf(Text("save_failed").c_str(),menu.name.c_str());
    if (closeDialog) closeDialog();
    Notice(text,LOC(state,"<LOC _Ok>OK"),true);
}
} // namespace Moho
