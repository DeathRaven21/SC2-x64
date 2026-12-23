#include "rule_entities.h"
#include "DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_save_session.h"
#include "stock_local_files.h"
#include <filesystem>

namespace {
using namespace Moho;
using stockskirmish::Require;

using stockfiles::Controls;

void Setup(ui::SceneRuntime& ui,lua_State* state) {
    ui.host.width=1280;
    ui.host.height=720;
    ui.host.resolve=[](const char* name) {
        auto path=ui::ScenePath(name,ui::SceneWindowSuffix().c_str());
        return DISK_GetFileSystem()->Resolve(path.c_str());
    };
    ui.ticks.clock=[] { return 1.; };
    ui.builtins.play=[](const char*) { return true; };
    ui.builtins.execute=[](const char*) {};
    ui::SceneScriptHost scripts;
    scripts.state=state;
    ui.Initialize(scripts);
}

std::string launch;
int balance;
void Observe(Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
    stockworld::Session view(sim,client);
    view.Prepare("factory={}");
    slot.Restore(view);
    auto* unit=view.receiver.FindUnit({0});
    Require(unit && sim.mArmies.size()==2 && sim.mArmies[1]->GetBrain()->mSkirmish,"skirmish");
    ResearchPanel tech(view.L,view.orders);
    tech.Load();
    if (slot.Loaded()) {
        Require(sim.mTick==11 && unit->mSelectionSets.count("primary"),"restored tick and group");
        auto* army=view.receiver.Player().Army(0);
        auto* first=army->FindResearch(tech.Id("ULB_REGENERATION"));
        auto* next=army->FindResearch(tech.Id("ULB_RADAR"));
        Require(first && next && !first->completed && !next->completed && next->count==1 &&
                tech.Available()==balance,"restored research queue and balance");
        for (int i=0;i<30;++i) client.Advance();
        Require(first->completed && next->completed && !army->mResearchSpent && sim.mTick==41,
                "research did not resume");
        std::printf("restored tick 11, AI and selection intact, research complete at tick %d\n",sim.mTick);
        return;
    }
    unit->AddSelectionSet("primary");
    Require(tech.TryResearch("ULB_REGENERATION") && tech.TryResearch("ULB_RADAR"),"research orders");
    client.Advance();
    balance=tech.Available();
    BasicBDFLoadInterface bdf;
    ui::SceneDisplay display;
    ui::SceneRuntime ui{bdf,display};
    Setup(ui,view.L);
    auto baseline=ui.actions.Size();
    {
        LocalSaveMenus files(ui,view.L,view.launches);
        Controls controls{ui,display,files};
        if (!files.OpenLoad()) throw std::runtime_error("open load list: "+files.LastError());
        Require(!controls.Rows().Count(),"invalid entries in load list");
        Require(!files.Current()->Find("b_01")->enabled,"load enabled on empty list");
        controls.Click(*files.Current(),"b_03");
        int writes=0;
        auto save=[&](const std::string& path,std::string& error) {
            ++writes;
            if (path=="Fail.sav") { error="Backend save failed";return false; }
            if (slot.Save(path.c_str(),view)) return true;
            error=slot.LastError();
            return false;
        };
        Require(files.OpenSave(save),"open save");
        Require(files.Current()->Find("edit_name")->style.text=="Save4","name collision handling");
        for (auto* name:{"NUL","Save1","save2","SAVE3","truncated","unrelated","z_latest","bad/name","Fail"}) {
            controls.WriteName(name);
            controls.Error();
        }
        Require(writes==1,"invalid names passed to writer");
        controls.WriteName("Native");
        if (!files.LastError().empty()) throw std::runtime_error(files.LastError());
        Require(writes==2 && !files.Visible() && files.LastSaved()=="Native.sav" &&
                !ui.edits.Current(),"publish native save");
        Require(files.OpenSave(save),"reopen");
        controls.WriteName("native");
        controls.Error();
        Require(writes==2,"accepted case-insensitive collision");
        controls.Click(*files.Current(),"b_03");
        Require(files.OpenLoad() && controls.Rows().Count()==1,"native save missing");
        auto& rows=controls.Rows();
        Require(rows.items[0]=="Native","unexpected local entry");
        rows.items[0]="missing";
        controls.Click(*files.Current(),"lb_manager",0);
        controls.Click(*files.Current(),"b_01");
        controls.Error();
        Require(files.TakeLoad().empty(),"missing file accepted");
        rows.items[0]="Native";
        controls.Click(*files.Current(),"lb_manager",0);
        controls.Click(*files.Current(),"b_01");
        launch=files.TakeLoad();
        Require(launch=="Native.sav" && files.TakeLoad().empty() && !files.Visible(),
                "load should be delivered once");
    }
    Require(ui.actions.Size()==baseline && display.scenes.empty() && !ui.edits.Current(),"session UI cleanup");
    std::printf("saved %s tick %d research balance %d\n",launch.c_str(),sim.mTick,balance);
}

void Title() {
    stockfrontend::Context ctx;
    LocalSaveMenus files(ctx.ui,ctx.L,ctx.launches);
    FrontendSkirmish frontend(ctx.ui,ctx.exit,ctx.prefs,ctx.L,ctx.maps,ctx.launches);
    frontend.host.reverb=[](const char*) {};
    frontend.host.play=[](const char*,SoundHandle&) {};
    int other=0;
    frontend.mainHost.savedGames=[&](int mode,bool campaign,bool show) { other+=mode==1 && campaign && show; };
    frontend.mainHost.resume=[&] { ++other; };
    frontend.mainHost.replays=[&](int,bool) { ++other; };
    files.Bind(frontend);
    Require(frontend.Initialize(),"frontend");
    Controls controls{ctx.ui,ctx.display,files,&frontend};
    auto& main=*frontend.main.menu;
    controls.Click(main,"rb_campaign");
    controls.Click(main,"rb_loadsavedcampaign");
    controls.Click(main,"rb_continue");
    controls.Click(main,"rb_extras");
    controls.Click(main,"rb_replays");
    Require(other==3 && !files.Visible(),"unrelated menu commands");
    Require(files.OpenLoad(true),"open campaign files");
    auto& campaigns=controls.Rows();
    Require(campaigns.Count()==2 && campaigns.items[0]=="Z_latest" && campaigns.items[1]=="A_first",
            "campaign order and filter");
    Require(!files.ContinueCampaign() && files.Visible(),"no Continue while choosing a slot");
    controls.Click(*files.Current(),"lb_manager",1);
    controls.Click(*files.Current(),"b_01");
    Require(files.TakeLoad()=="A_first.sav","choose an older campaign");
    Require(files.ContinueCampaign() && !files.ContinueCampaign() &&
            files.TakeLoad()=="Z_latest.sav" && files.TakeLoad().empty(),"newest campaign only");
    std::puts("campaign menu and Continue exclude newer skirmish");
    controls.Click(main,"rb_skirmish");
    controls.Click(main,"rb_loadsavedgame");
    Require(controls.Rows().Count()==1 && controls.Rows().items[0]=="Native","title slots");
    controls.Click(*files.Current(),"lb_manager",0);
    controls.Click(*files.Current(),"b_01");
    Require(files.TakeLoad()==launch && !ctx.launches.Pending(),"title selection");
    frontend.Shutdown();
    Require(ctx.display.scenes.empty() && !ctx.prefs.HasFile(),"title release");
    std::puts("title chose the same private slot");
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        namespace paths=std::filesystem;
        Require(paths::exists("sAvE1.SAV") && paths::is_directory("save2.SAV.writing") &&
                paths::is_directory("Save3.sav") && !paths::exists("Native.sav"),"private stage");
        UserUnit::RegisterReflection();
        if (stocksave::Run(true,Observe,argv[1],nullptr,nullptr)!=0) return 1;
        {
            stockfiles::Mount mount(argv[1]);
            Title();
        }
        if (stocksave::Run(true,Observe,argv[1],nullptr,nullptr,launch.c_str())!=0) return 1;
        std::puts("stocklocalfiles passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stocklocalfiles: %s\n",error.what());
        return 1;
    }
}
