#include "stock_frontend_native.h"
#include "FrontendFileMenus.h"
#include "MultiplayerResultsMenu.h"
#include "SCGameSessionServices.h"
#include "replaysession_fixture.h"
#include "gpg/Str.h"

namespace {
using namespace Moho;
void Check(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* name:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(name,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Directories : UserDirectories {
    bool Documents(std::wstring&) const override { return false; }
    void Create(const std::wstring& path) const override {
        Check(path==L"savegames\\" || path==L"replays\\","unexpected directory");
    }
};
struct Search : SpecialFileSearch {
    std::wstring profile,extension;
    Handle First(const wchar_t* pattern,Entry& out) override {
        std::wstring path=pattern;
        if (path==L"savegames\\*" || path==L"replays\\*") {
            out={true,profile};
            return 1;
        }
        auto pos=path.find(L"*.");
        Check(pos!=std::wstring::npos,"unexpected extension");
        extension=path.substr(pos+1);
        out={false,L"First"+extension};
        return 2;
    }
    unsigned row=0;
    bool Next(Handle h,Entry& out) override {
        if (h==1) return false;
        if (row++==0) { out={false,L"Second"+extension};return true; }
        return false;
    }
    unsigned LastError() override { return 18; }
    void Close(Handle) override { row=0; }
};
bool Stat(const char* name,DiskFileInfo& info) {
    std::string path=name;
    info.fileTime=path.find("Second.")!=std::string::npos?3:2;
    return path.find("First.")!=std::string::npos || info.fileTime==3;
}
std::wstring source,destination;
bool Copy(const wchar_t* from,const wchar_t* to,bool failIfExists,std::string&) {
    Check(!failIfExists && source.empty(),"unexpected copy");
    source=from;
    destination=to;
    return true;
}
struct ReplayStream : gpg::Stream {
    std::string bytes=replaysession::Bytes("match");
    ReplayStream() {
        mReadStart=mReadPos=bytes.data();
        mReadEnd=mReadStart+bytes.size();
    }
};
struct Test : stockfrontend::Context {
    Directories directories;
    Search search;
    SpecialDirectories paths{directories,{}};
    SpecialFileServices storage{paths,search,Stat};
    FrontendFileMenus files{ui,L,launches,storage};
    FrontendSkirmish frontend{ui,exit,prefs,L,maps,launches};
    ui::ListBox::Font rows{18.f,0,{}};
    std::string written;
    Test() {
        storage.copy=Copy;
        files.save.save=[this](const std::string& path) {
            written=path;
            return true;
        };
        ui.ticks.clock=[] { return 1.; };
        frontend.host.reverb=[](const char*) {};
        frontend.host.play=[](const char*,SoundHandle&) {};
        frontend.setupHost.random=[](int n) { return n?1%n:0; };
        frontend.sessionHost.random=[] { return 123u; };
        frontend.sessionHost.ticks=[] { return std::int64_t(20); };
        frontend.services.elapsedTicks=[] { return 1234u; };
        files.replay.open=[](const char* path,ReplayAccess access) {
            Check(access==ReplayAccess::Read && std::strstr(path,"replays\\"),"unexpected replay path");
            return std::make_unique<ReplayStream>();
        };
        files.saved.load=[&](const std::string& path,lua_State* state) {
            Check(state==L && !path.compare(0,10,"savegames\\"),"unexpected save path");
            SavedGameLaunch launch;
            launch.mName=path;
            return launch;
        };
        frontend.BindFiles(files);
    }
    void Click(ui::Scene& scene,const char* name,bool launched=false,int row=-1) {
        auto* e=scene.Find(name);
        if (!e || !e->visible || !e->enabled) throw std::runtime_error(std::string("Unavailable ")+name);
        MauiEvent event;
        event.keyCode=1;
        event.x=float(e->rect.x0+e->rect.x1)/2;
        event.y=float(e->rect.y0+e->rect.y1)/2;
        if (row>=0) {
            auto* current=launched?files.List(*e):frontend.List(*e);
            Check(current && current->element==e && row<current->Count(),"missing file list row");
            auto& list=*current;
            list.font=&rows;
            list.EnsureVisible(unsigned(row));
            event.x=float(e->rect.x0+6);
            event.y=float(e->rect.y0)+(row-int(list.first)+.5f)*rows.height;
        }
        auto* hit=ui::PickSceneControl(display.scenes,int(event.x),int(event.y),false);
        std::printf("click %s hit %s\n",name,hit?hit->name.c_str():"none");
        auto* target=hit;
        while (target && target!=e) target=static_cast<ui::Element*>(target->parent);
        Check(target==e,"button not reachable");
        for (auto type:{MET_ButtonPress,MET_ButtonRelease}) {
            event.type=type;
            if (launched) files.Dispatch(*hit,event);
            else frontend.Dispatch(*hit,event);
        }
        if (launched) ui.ticks.Update(1.f/60,&ui.stack);
        else frontend.Update(1.f/60);
        Check(lua_gettop(L)==0,"stack after click");
    }
    void ReplaySave() {
        auto services=std::make_shared<SCGameSessionServices>();
        SCGameSessionHost host;
        host.lua=L;
        host.services=services;
        auto session=SCGameSessionManager::Create(host);
        std::function<void(int,bool)> stale;
        {
            MultiplayerResultsMenu results(ui,L,*session,*services);
            files.BindResults(results);
            stale=results.host.replayMenu;
            results.menu.Initialize();
            results.menu.Activate(true);
            Check(services->summary && services->summaryVisible,"no summary");
            auto& replay=*files.replays.Current();
            Click(*services->summary,"btn_savereplay",true);
            auto* edit=replay.Find("edit_name");
            Check(files.replays.Mode()==0 && replay.visible && ui.edits.Current()==edit,"open replay save");
            Click(replay,"lb_manager",true,1);
            Check(edit->style.text=="Second","selected replay");
            MauiEvent key;
            key.type=MET_Char;
            key.keyCode=27;
            files.Dispatch(*edit,key);
            for (auto ch:std::string("Local replay")) {
                key.keyCode=ch;
                files.Dispatch(*edit,key);
            }
            Check(edit->style.text=="Local replay","edit replay name");
            Click(replay,"b_01",true);
            Check(!replay.visible && !ui.edits.Current(),"replay edit focus retained");
            Check(!source.compare(0,8,L"replays\\") &&
                  destination==gpg::STR_Utf8ToWide(files.replay.files.Path("Local replay").c_str()),"copy request");
        }
        // Returning to the title owns any aliases that were still around
        // after viewing results. The old callback must now be inert.
        Check(frontend.Initialize(),"return from results");
        stale(0,true);
        Check(files.replays.Current() && !files.replays.Current()->visible,"stale results action");
        Click(*frontend.main.menu,"rb_campaign");
        Click(*frontend.main.menu,"rb_continue");
        auto resumed=launches.Take();
        Check(resumed && resumed->mManager && !resumed->mReplay &&
              resumed->mName==files.save.files.Path("Second",true),"continue latest save");
        frontend.Shutdown();
    }
    void Exercise() {
        auto baseline=ui.actions.Size();
        Check(frontend.Initialize(),"frontend initialization");
        auto player=GetUserProfileName(L);
        std::printf("profile [%s]\n",player.c_str());
        search.profile=gpg::STR_Utf8ToWide(player.c_str());
        auto& main=*frontend.main.menu;
        auto& mgr=*files.saves.Current();
        Click(main,"rb_skirmish");
        Click(main,"rb_loadsavedgame");
        Check(mgr.visible && files.saves.Active() && !files.saves.Campaign() &&
              files.saves.Mode()==1 && files.saves.list.Count()==2,"open load skirmish");
        Click(mgr,"lb_manager",false,0);
        Check(mgr.Find("edit_name")->style.text=="Second","save selection");
        Click(mgr,"b_02");
        Check(files.Dialog().IsOpen() && files.saves.Pending()=="Second","delete confirmation");
        Click(*files.Dialog().Current(),"b_2_2");
        Check(!files.Dialog().IsOpen(),"cancel delete");
        Click(mgr,"b_03");
        Check(!mgr.visible && !files.saves.Active(),"close load skirmish");
        files.OpenSaved(0,false);
        auto* edit=mgr.Find("edit_name");
        Check(edit && ui.edits.Current()==edit && edit->visible,"save edit focus");
        Click(mgr,"lb_manager",false,1);
        Click(mgr,"b_01");
        Check(files.Dialog().IsOpen() && written.empty(),"overwrite confirmation");
        Click(*files.Dialog().Current(),"b_1_2");
        Check(!files.saves.Active() && !ui.edits.Current() && files.Dialog().IsOpen() &&
              written==files.save.files.Path("First",false),"save request");
        files.save.SaveFinished(true);
        Check(!files.Dialog().IsOpen(),"save completion");
        Click(main,"rb_extras");
        Click(main,"rb_replays");
        auto& replay=*files.replays.Current();
        Check(replay.visible && files.replays.Mode()==1 && files.replays.list.Count()==2,"open replay");
        Click(replay,"lb_manager",false,0);
        Check(replay.Find("edit_name")->style.text=="First","replay selection");
        Click(replay,"b_01");
        auto game=launches.Take();
        Check(game && game->mReplay && game->mName==replaysession::Name() && game->mInfo &&
              game->mClients && phase.phase==1,"replay launch");
        Click(replay,"b_03");
        Click(main,"rb_campaign");
        Click(main,"rb_loadsavedcampaign");
        Check(mgr.visible && files.saves.Campaign(),"open load campaign");
        Click(mgr,"lb_manager",false,1);
        Click(mgr,"b_01");
        game=launches.Take();
        Check(game && !game->mReplay && game->mName.find("First.")!=std::string::npos,"save launch");
        Check(game->mManager && phase.phase==1 && !mgr.visible && !files.Dialog().IsOpen(),"saved session");
        frontend.Shutdown();
        Check(!files.saved.scenario && !files.saved.currentManager,"save callbacks retained");
        Check(ui.actions.Size()==baseline && display.scenes.empty(),"frontend cleanup");
        game.reset();
        ReplaySave();
        Check(ui.actions.Size()==baseline && display.scenes.empty(),"bindings or scenes retained");
        ui.host.width=1920;
        ui.host.height=1080;
        Check(frontend.Initialize(),"reinitialize at 1080p");
        Click(*frontend.main.menu,"rb_skirmish");
        Click(*frontend.main.menu,"rb_loadsavedgame");
        Click(*files.saves.Current(),"lb_manager",false,1);
        Click(*files.saves.Current(),"b_02");
        Check(files.Dialog().IsOpen(),"reopened dialog");
        frontend.Shutdown();
        Check(!files.Dialog().IsOpen() && !files.saves.Active() && !ui.edits.Current() &&
              display.scenes.empty() && ui.actions.Size()==baseline && !ui.ticks.focus,"shutdown during dialog");
        Check(!prefs.HasFile() && !lua_gettop(L),"private user state");
    }
};
} // namespace

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount files;
        Test test;
        test.Exercise();
        std::puts("stockfilemenus passed");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockfilemenus: %s\n",e.what());
        return 1;
    }
}
