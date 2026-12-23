#include "saveloadfiles_native.h"
#include "saveloadmanager_fixture.h"
#include "../src/moho/SaveLoadManager.h"
#include "../src/moho/SavedGameRequests.h"
#include "../src/moho/SavedGameSession.h"
#include "gpg/Log.h"

namespace saveloadmanager {
using namespace Moho;
struct Log final : gpg::LogTarget {
    void OnMessage(int kind,const std::string& value,const std::vector<std::string>&,int) override {
        Check(kind==1);
        Warning(value.c_str());
    }
};
static bool ProbePath(const char* path,DiskFileInfo& out) { return Inspect(path,out.fileTime); }
struct Native : NativeServices {
    ui::Scene scene;
    ui::Element edit;
    SaveLoadMenuHost service;
    SaveLoadMenu owner{service};
    DialogHost view;
    UIDialog dialog{view};
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    SavedGameSession session{queue};
    UserEntityMap entities;
    SavedGameRequests requests{paths,entities,{},{},{},{},[](const std::wstring&) { return 1u; }};
    SaveLoadManager manager{owner,state.Get(),host,Owner};
    bool loading=false;
    std::array<std::function<void()>,3> actions;
    void CheckLifetime() {
        SaveLoadMenuHost h;
        h.localize=Localized;
        SaveLoadMenu other(h);
        std::function<void()> erase,cancel;
        std::function<void(const std::string&)> late;
        {
            SaveLoadManager temp(other,state.Get(),host);
            temp.Bind(dialog,session,&requests);
            temp.closeDialog=[] { Check(false); };
            temp.showDialog=[&](const DialogRequest& request) {
                erase=request.callbacks[0];
                cancel=request.callbacks[1];
            };
            temp.input.erase("late");
            late=temp.input.save;
            Check(!temp.save("ignored"));
        }
        Check(erase && cancel && late && requests.completed);
        erase();
        cancel();
        late("discarded");
        requests.completed({false,"ignored"});
        h.refreshList(other);
        Check(other.Pending()=="late");
    }
    Native() {
        Begin();
        if (!i) CheckLifetime();
        host.stat=ProbePath;
        host.remove=Remove;
        Check(!state.Run(script,"@manager"));
        service.load=[this](const char*,const char*) { return &scene; };
        service.localize=Localized;
        service.focus=[](ui::Element* e) { Check(!e);Focus(); };
        owner.Initialize();
        owner.Open(0,Campaign(),false);
        edit.name="edit_name";
        edit.kind=ui::Kind::Edit;
        scene.AddLayer(edit);
        service.editFocus=[](ui::Element&,bool show) { Check(!show);Closed(); };
        manager.Bind(dialog,session,&requests);
        manager.input.scenario=[this] {
            auto* L=state.Get();
            lua_getglobal(L,"scenario");
            LuaObject info(L,-1);
            lua_pop(L,1);
            return info;
        };
        if (HasCaption()) manager.input.Suggest();
        manager.loadingSave=&loading;
        manager.showDialog=[this](const DialogRequest& r) {
            Check(!r.tutorial && r.pause && !r.labels[2] && !r.callbacks[2]);
            actions=r.callbacks;
            Dialog(r.text,r.labels[0],r.labels[1],bool(actions[0]),bool(actions[1]),r.waiting);
        };
        manager.closeDialog=Hidden;
        if (Manager()) manager.syncStats=Stats;
        manager.save=SaveRequest;
        // Success goes through the actual launch queue, with an in-memory
        // session. Errors stop at the two output strings of the load service.
        session.load=[this](const std::string& path,lua_State* L) {
            Check(L==state.Get());
            SavedGameLaunch prepared;
            prepared.mName=path;
            return prepared;
        };
        manager.load=[this,bound=manager.load](const std::string& path,std::string& code,std::string& detail) {
            if (!LoadRequest(path,code,detail)) return false;
            phase.phase=11;
            Check(bound(path,code,detail));
            auto launch=queue.Take();
            Check(phase.phase==1 && launch && launch->mName==path);
            return true;
        };
        service.refreshList=[](SaveLoadMenu&) { Refresh(); };
    }
    void Save(const char* name) { manager.input.save(name); }
    void Load(const char* name) { manager.input.load(name); }
    void Delete(const char* name) {
        service.controller=Controller();
        manager.input.erase(name);
        service.controller=false;
    }
    void Finished(bool ok) { requests.completed({ok,{}}); }
    void Reply(U n) {
        auto cb=actions[n];
        actions={};
        if (cb) cb();
        std::printf(" pending[%s]",owner.Pending().c_str());
    }
    void Continue() {
        auto f=std::move(service.editFocus);
        service.editFocus={};
        owner.Open(0,false,false);
        service.editFocus=std::move(f);
        manager.Continue();
        Check(owner.Campaign());
    }
    void Dump() {
        auto* L=state.Get();
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf(" %u %s\n",unsigned(loading),lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace saveloadmanager
int main(int argc,char** argv) {
    saveloadmanager::Log log;
    gpg::GetLogBuffer()->AddTarget(&log);
    return saveloadmanager::Run<saveloadmanager::Native>(argc,argv);
}
