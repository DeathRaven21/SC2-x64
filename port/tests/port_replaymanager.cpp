#include "replaymanager_fixture.h"
#include "replaysession_fixture.h"
#include "../src/moho/ReplayManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SpecialFileLua.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace replaymanager {
using namespace Moho;
struct Directories : UserDirectories {
    bool Documents(std::wstring&) const override { Check(false);return false; }
    void Create(const std::wstring&) const override { Check(false); }
};
struct Search : SpecialFileSearch {
    Handle First(const wchar_t*,Entry&) override { Check(false);return invalid; }
    bool Next(Handle,Entry&) override { Check(false);return false; }
    unsigned LastError() override { return 18; }
    void Close(Handle) override {}
};
static bool Info(const char* path,DiskFileInfo&) { return Stat(path); }
static bool Copy(const wchar_t* from,const wchar_t* to,bool fail,std::string& problem) {
    problem=error;
    return Duplicate(from,to,fail);
}
struct Stream : gpg::Stream {
    std::string bytes;
    Stream():bytes(replaysession::Bytes("match")) {
        mReadStart=mReadPos=bytes.data();
        mReadEnd=mReadStart+bytes.size();
    }
};
static std::unique_ptr<gpg::Stream> Open(const char* path,ReplayAccess access) {
    Check(access==ReplayAccess::Read);
    if (!Read(path)) return {};
    return std::make_unique<Stream>();
}
struct Native {
    struct Log final : gpg::LogTarget {
        void OnMessage(int kind,const std::string& value,const std::vector<std::string>&,int) override {
            Check(kind==1);
            Warning(value.c_str());
        }
    } log;
    Directories directories;
    SpecialDirectories paths{directories,{}};
    Search search;
    SpecialFileServices files{paths,search,Info,nullptr,Remove,Copy};
    ScriptState state;
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    ui::Scene scene;
    ReplayMenuHost host;
    ReplayMenu menu{host};
    ReplayManager manager{menu,state.Get(),files,queue,[]() -> std::optional<std::string> {
        if (SignedIn()) return Account();
        return std::nullopt;
    }};
    std::array<std::function<void()>,3> actions;
    void CheckLifetime() {
        ReplayMenuHost local;
        local.localize=[](const char*,const char*) { return "failure: %s"; };
        ReplayMenu owner(local);
        DialogHost dialogHost;
        UIDialog dialog(dialogHost);
        std::function<void()> erase,cancel,close;
        {
            ReplayManager probe(owner,state.Get(),files,queue);
            probe.Bind(dialog);
            probe.closeDialog=[] { Check(false); };
            probe.showDialog=[&](const DialogRequest& r) {
                if (r.callbacks[1]) {
                    erase=r.callbacks[0];
                    cancel=r.callbacks[1];
                } else {
                    Check(!std::strcmp(r.text,"failure: sample"));
                    close=r.callbacks[0];
                }
            };
            local.deleteReplay("sample");
            probe.SaveFinished(false);
        }
        Check(erase && cancel && close);
        erase();
        cancel();
        close();
        local.saveReplay("late");
        local.loadReplay("late");
        local.deleteReplay("late");
        local.refreshList(owner.list);
        Check(owner.Pending()=="sample");
    }
    Native() {
        CheckLifetime();
        gpg::GetLogBuffer()->AddTarget(&log);
        host.load=[this](const char*,const char*) { return &scene; };
        host.localize=Local;
        host.setPaused=[](bool on) { Check(!on);Closed(); };
        manager.files.profile=Profile;
        manager.files.directory=[] { return root; };
        manager.files.extension=Extension;
        manager.showDialog=[this](const DialogRequest& r) {
            Check(!r.tutorial && !r.waiting && r.pause && !r.labels[2] && !r.callbacks[2]);
            actions=r.callbacks;
            Dialog(r.text,r.labels[0],r.labels[1],bool(actions[0]),bool(actions[1]));
        };
        manager.closeDialog=Hidden;
        manager.open=Open;
        manager.Bind();
        host.refreshList=[](ui::ListBox&) { Refresh(); };
    }
    void Begin() {
        replaysession::trial=i;
        Check(!state.Run(script,"@manager"));
    }
    void Delete(const char* name) { host.deleteReplay(name); }
    void Save(const char* name) { host.saveReplay(name); }
    void Load(const char* name) {
        phase.phase=11;
        host.loadReplay(name);
        auto session=queue.Take();
        if (!session) { Check(phase.phase==11);return; }
        Check(phase.phase==1 && session->mReplay && session->mClients && session->mInfo);
        Check(session->mName==replaysession::Name() && session->mInfo->AsNew()->mRandomSeed==replaysession::Seed());
        Launch();
    }
    void Finished(bool ok) { manager.SaveFinished(ok); }
    void Reply(U n) {
        auto cb=actions[n];
        actions={};
        if (cb) cb();
        std::printf(" pending[%s]",menu.Pending().c_str());
    }
    void Dump() {
        auto* L=state.Get();
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf(" %s\n",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace replaymanager
int main(int argc,char** argv) { return replaymanager::Run<replaymanager::Native>(argc,argv); }
