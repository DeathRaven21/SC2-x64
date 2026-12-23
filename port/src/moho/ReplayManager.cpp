#include "ReplayManager.h"
#include "DiskInternals.h"
#include "Localization.h"
#include "SpecialFileLua.h"
#include "UIFileValidation.h"
#include "gpg/Log.h"
#include "gpg/Str.h"

namespace Moho {
ReplayManager::ReplayManager(ReplayMenu& owner,lua_State* L,SpecialFileServices& host,
                             SessionLaunchQueue& launches,ReplayFiles::Account account)
    : menu(owner),state(L),storage(host),queue(launches),files(L,host,std::move(account)) {}

void ReplayManager::Bind() {
    std::weak_ptr<int> valid=lifetime;
    menu.host.refreshList=[this,valid](ui::ListBox& list) { if (!valid.expired()) files.Refresh(list); };
    menu.host.saveReplay=[this,valid](const std::string& name) { if (!valid.expired()) Save(name); };
    menu.host.loadReplay=[this,valid](const std::string& name) { if (!valid.expired()) Load(name); };
    menu.host.deleteReplay=[this,valid](const std::string& name) { if (!valid.expired()) Delete(name); };
}

void ReplayManager::Bind(UIDialog& dialog) {
    showDialog=[&dialog](const DialogRequest& request) { dialog.Show(request); };
    closeDialog=[&dialog] { dialog.SetVisible(false); };
    Bind();
}

std::string ReplayManager::Text(const char* group,const char* key) const {
    return menu.host.localize?menu.host.localize(group,key):key;
}

bool ReplayManager::Exists(const std::string& path) const {
    DiskFileInfo info{};
    auto stat=storage.stat?storage.stat:disk::StatLocal;
    return stat(path.c_str(),info);
}

void ReplayManager::Notice(const std::string& text,const std::string& ok,bool close) {
    if (!showDialog) return;
    DialogRequest request;
    request.pause=true;
    request.text=text.c_str();
    request.labels[0]=ok.c_str();
    if (close) {
        std::weak_ptr<int> valid=lifetime;
        request.callbacks[0]=[this,valid] { if (!valid.expired() && closeDialog) closeDialog(); };
    }
    showDialog(request);
}

void ReplayManager::Confirm(const char* key,void (ReplayManager::*action)()) {
    if (!showDialog) return;
    auto no=LOC(state,"<LOC _No>No");
    auto yes=LOC(state,"<LOC _Yes>Yes");
    auto text=Text("save_load_menu",key);
    DialogRequest request;
    request.pause=true;
    request.text=text.c_str();
    request.labels={yes.c_str(),no.c_str()};
    std::weak_ptr<int> valid=lifetime;
    request.callbacks[0]=[this,valid,action] {                                 // 0xc8c090, 0xc8c0a0
        if (!valid.expired()) (this->*action)();
    };
    request.callbacks[1]=[this,valid] {                                        // 0xc8c0b0
        if (!valid.expired() && closeDialog) closeDialog();
    };
    showDialog(request);
}

void ReplayManager::Save(const std::string& name) {
    auto warning=FilenameValidationMessage(state,name);
    if (!warning.empty()) {
        auto ok=LOC(state,"<LOC _Ok>OK");
        ok=LOC(state,ok.c_str());
        Notice(LOC(state,warning.c_str()),ok);
        return;
    }
    menu.pending=files.Path(name);
    if (Exists(files.Path(name,true)) || Exists(menu.pending)) Confirm("overwrite_save",&ReplayManager::Copy);
    else Copy();
}

void ReplayManager::Load(const std::string& name) {
    if (showDialog) {
        auto text=Text("save_load_menu","loading");
        DialogRequest request;
        request.pause=true;
        request.text=text.c_str();
        showDialog(request);
    }
    auto path=files.Path(name);
    if (!Exists(path)) path=files.Path(name,true);
    auto session=OpenReplaySession(path.c_str(),state,open);
    if (!session) {
        auto ok=LOC(state,"<LOC _Ok>OK");
        Notice(Text("replay_menu","replay_failed"),ok);
        return;
    }
    if (closeDialog) closeDialog();
    queue.Begin(std::move(session));
}

void ReplayManager::Delete(const std::string& name) {
    menu.pending=name;
    Confirm("confirm_delete",&ReplayManager::Erase);
}

void ReplayManager::Erase() {
    if (storage.remove) {
        DISK_RequestDelete(files.Path(menu.pending,true).c_str(),storage.remove);
        DISK_RequestDelete(files.Path(menu.pending).c_str(),storage.remove);
    }
    menu.pending.clear();
    if (menu.host.refreshList) menu.host.refreshList(menu.list);
}

void ReplayManager::Copy() {
    menu.Activate(false);
    auto from=files.Path(LOC(state,"<LOC Engine0030>LastGame"));
    std::string error;
    if (storage.copy && !storage.copy(gpg::STR_Utf8ToWide(from.c_str()).c_str(),
                                     gpg::STR_Utf8ToWide(menu.pending.c_str()).c_str(),false,error))
        gpg::LOG_Printf("Unable to copy replay file: %s",error.c_str());
}

// No direct caller of this completion entry was found in the PC executable.
void ReplayManager::SaveFinished(bool success) {
    if (success) {
        if (closeDialog) closeDialog();
        return;
    }
    auto text=Text("save_load_menu","save_failed");
    // The PC call passes a complete 28-byte string to a variadic formatter.
    // Substitute the text directly to keep the object layout out of formatting.
    auto pos=text.find("%s");
    if (pos!=std::string::npos) text.replace(pos,2,menu.pending);
    Notice(text,LOC(state,"<LOC _Ok>OK"),true);
}
} // namespace Moho
