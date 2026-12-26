#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_save_session.h"
#include "terrain_frame_native.h"
#include "../src/moho/SaveLoadPanel.h"
#include "../src/moho/UnitOverlay.h"
#include <fstream>

namespace saveview {
using namespace terrainframe;
using Panel=ui::SaveLoadPanel;
using Action=Panel::Action;
using Mode=Panel::Mode;
namespace fs=std::filesystem;
gal::DeviceD3D9* renderer=nullptr;
CD3DDeviceResources* devices=nullptr;
const char* output=nullptr;

void Observe(Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
    stockworld::Session s(sim,client);
    s.Prepare("");
    slot.Restore(s);
    Library library;
    draw::UnitOverlay overlay(library);
    ui::ScenePainter painter(*devices);
    Panel panel;
    if (!painter.Initialize(s.L) || !panel.Initialize(painter,s.L,width,height))
        throw std::runtime_error("Manager initialization "+painter.Error()+" "+panel.LastError());
    World world("SC2_MP_001");
    TerrainRenderData gpu;
    draw::TerrainView terrain;
    draw::TerrainFrame frame;
    Require(gpu.Upload(*world.terrain,*renderer,*devices,library),"Terrain upload");
    Require(terrain.Resize(*renderer,width,height),"Terrain targets");
    auto target=terrain.Color();
    auto center=s.receiver.FindUnit({0})->mPosition;
    CameraImpl controller(world.map->Width(),world.map->Height());
    ConfigureWorldCamera(controller,*world.map,{0,0},{float(width),float(height)},&center,80.f);
    frame.focusDistance=controller.EyeRange();
    auto draw=[&](const char* file=nullptr,const ui::Element* hover=nullptr) {
        Require(terrain.Draw(*renderer,library,*devices,gpu,*world.terrain,*world.environment,
                             controller.View(),frame,backdrop,{},nullptr,nullptr),"Underlying scene");
        gal::OutputContext context;
        gal::Viewport old;
        renderer->GetOutput(context);
        renderer->GetViewport(old);
        renderer->BeginScene();
        renderer->SetOutput({target,nullptr,~0u,~0u});
        renderer->SetViewport({0,0,width,height,0,1});
        bool ok=panel.Draw(overlay.Primitives(),painter,{int(width),int(height),hover,nullptr,{}});
        renderer->EndScene();
        renderer->SetOutput(context);
        renderer->SetViewport(old);
        Require(ok,"Drawing manager "+painter.Error());
        return Readback(*renderer,target,file);
    };
    auto element=[&](const char* name) -> const ui::Element& {
        auto* e=panel.Find(name);
        Require(e!=nullptr,"Missing manager control "+std::string(name));
        return *e;
    };
    auto pick=[&](const char* name) -> const ui::Element& {
        auto& e=element(name);
        auto r=e.rect;
        int x=(r.x0+r.x1)/2,y=(r.y0+r.y1)/2;
        Require(panel.Pick(x,y)==&e,"Manager hit "+std::string(name));
        return e;
    };
    auto type=[&](const char* value) {
        panel.Character(1);
        while (*value) panel.Character(*value++);
    };
    auto blank=draw();
    Require(panel.Open(Mode::Load),"Open load list");
    Require(panel.Visible() && !element("b_01").enabled && !element("b_02").enabled &&
            !element("edit_name").visible,"Empty list");
    Require(panel.Click(element("b_01")).action==Action::None &&
            panel.Click(element("b_02")).action==Action::None &&
            panel.Click(pick("b_03")).action==Action::Cancel,"Disabled and close buttons");
    panel.Close();

    Require(panel.Open(Mode::Save) && element("edit_name").visible,"Save name field");
    auto initial=panel.Click(element("b_01"));
    Require(initial.action==Action::Save && initial.name=="Save2.sav","Skip unrelated file");
    type("LPT1");
    Require(panel.Key(VK_RETURN).action==Action::None,"Reserved device");
    type("save1");
    Require(panel.Key(VK_RETURN).action==Action::None,"Existing file");
    type("InProgress");
    Require(panel.Key(VK_RETURN).action==Action::None,"Existing staging directory");
    type(std::string(65,'W').c_str());
    Require(panel.Key(VK_RETURN).name==std::string(64,'W')+".sav","Name length cap");
    panel.Key(VK_LEFT);
    panel.Key(VK_HOME);
    panel.Key(VK_DELETE);
    panel.Character('A');
    Require(panel.Key(VK_RETURN).name=="A"+std::string(63,'W')+".sav","Edit long name");
    type("Play9");
    panel.Key(VK_BACK);
    panel.Character('_');
    panel.Character('1');
    panel.Character('/');
    Require(!panel.LastError().empty(),"Path separator rejected");
    panel.Key(VK_END);
    auto write=panel.Click(pick("b_01"));
    Require(write.action==Action::Save && write.name=="Play_1.sav","Edited new name");
    auto save=draw(output);
    Require(save==draw() && save!=blank,"Save image repeat");
    if (!slot.Save(write.name.c_str(),s)) throw std::runtime_error(slot.LastError());
    Require(panel.Key(VK_RETURN).action==Action::None && !element("b_01").enabled,
            "File created after opening");
    panel.Close();
    Require(panel.Open(Mode::Load),"Reopen player slot");
    auto& only=pick("save_row_0");
    Require(only.style.text=="Play_1" && !element("save_row_1").visible,"One valid local file");
    panel.Click(only);
    auto read=panel.Click(element("b_01"));
    Require(read.action==Action::Load && read.name==write.name,"Load confirmation");
    Require(panel.Click(only,true).name==read.name,"Double-click load");
    Require(panel.Key(VK_ESCAPE).action==Action::Cancel,"Cancel key");
    panel.Close();

    // Every link is in the disposable fixture directory and points only to
    // the new record above. This exercises paging without duplicating data.
    for (int i=0;i<40;++i)
        fs::create_hard_link(write.name,"Local_Match_"+std::to_string(100+i)+".sav");
    Require(panel.Open(Mode::Load),"Paged list");
    panel.Key(VK_END);
    std::string last=panel.Key(VK_RETURN).name;
    Require(last=="Play_1.sav","Last name");
    panel.Scroll(-100);
    panel.Click(pick("save_row_0"));
    Require(panel.Key(VK_RETURN).name=="Local_Match_100.sav","First name");
    panel.Click(pick("scrollbar_down"));
    Require(element("save_row_0").style.text=="Local_Match_101","Down");
    panel.Click(pick("scrollbar_up"));
    Require(element("save_row_0").style.text=="Local_Match_100","Up");
    panel.Click(pick("scrollbar_down_end"));
    Require(!element("scrollbar_down").enabled,"End of list");
    panel.Scroll(-100);
    panel.Key(VK_HOME);
    panel.Key(VK_DOWN);
    Require(panel.Key(VK_RETURN).name=="Local_Match_101.sav","Next row");
    panel.Resize(1366,768);
    pick("save_row_1");
    pick("b_03");
    panel.Resize(width,height);
    auto load=draw((std::string(output)+".load.png").c_str());
    Require(load==draw() && load!=save && draw(nullptr,&pick("save_row_2"))!=load,
            "Load image and hover");
    panel.Close();
    Require(panel.Open(Mode::Save),"Reopen save list");
    panel.Click(pick("save_row_0"));
    Require(!element("b_01").enabled && panel.Key(VK_RETURN).action==Action::None,
            "No replacement");
    panel.Character('X');
    Require(panel.Key(VK_RETURN).name=="X.sav","Replace highlighted name");
    panel.Close();
    Require(!panel.Visible() && draw()==blank && fs::is_regular_file(write.name),"Closed");

    // All links have the same timestamp, so the last page is sorted by
    // filename. A PC import with a matching stem must keep its own action.
    const char* pc="Play_1.SC2SkirmishSaveGame";
    const char* spaced="A First Match.SC2SkirmishSaveGame";
    for (auto* name:{pc,spaced,"ZZZ.SC2SkirmishSaveGameDLC","ZZZ.SC2SaveGame"})
        fs::create_hard_link(write.name,name);
    Require(panel.Open(Mode::Load),"Open imported slots");
    panel.Key(VK_HOME);
    Require(element("save_row_0").style.text=="A First Match" &&
            panel.Key(VK_RETURN).name==spaced,"Import with spaces");
    panel.Key(VK_END);
    Require(panel.Key(VK_RETURN).name==write.name,"Unexpected campaign or DLC row");
    panel.Key(VK_UP);
    Require(panel.Key(VK_RETURN).name==pc,"Identical stems resolved to one file");
    fs::rename(pc,"Moved.tmp");
    Require(panel.Key(VK_RETURN).action==Action::None &&
            panel.LastError()=="Save is no longer available." &&
            !element("b_01").enabled && panel.Visible(),"Missing import fell back to .sav");
    fs::rename("Moved.tmp",pc);
    panel.Close();
    Require(panel.Open(Mode::Save),"Write list after import");
    panel.Key(VK_HOME);
    Require(element("save_row_0").style.text=="Local_Match_100","Write list includes a PC file");
    panel.Close();
    std::puts("Imported rows preserve paths, refuse fallback and exclude DLC from base game");
    unsigned changed=0;
    for (unsigned i=0;i<load.size();++i) changed+=load[i]!=blank[i];
    Require(changed>100000,"Missing manager pixels");
    std::printf("Local slots 41 sizes 1280x720 1366x768 changed %u\n",changed);
    library.Verify();
}
} // namespace saveview

int main(int argc,char** argv) {
    using namespace saveview;
    if (argc!=4 || !fs::is_regular_file("Save1.sav") ||
        fs::file_size("Save1.sav")!=9 || !fs::is_directory("InProgress.sav.writing") ||
        fs::exists(argv[3]) || fs::exists(std::string(argv[3])+".load.png")) return 2;
    std::string sentinel;
    std::ifstream("Save1.sav") >> sentinel;
    if (sentinel!="unrelated") return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Display display;
        renderer=&display.Open();
        UserUnit::RegisterReflection();
        CDiskWatchHost watch;
        D3DResourceCalls calls;
        calls.watch=&watch;
        calls.resources=&ResourceManager::Get();
        calls.read=DISK_CopyFile;
        CD3DDeviceResources resources(calls);
        devices=&resources;
        output=argv[3];
        return stocksave::Run(true,Observe,argv[1],argv[2],devices);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Save panel failed at %s\n",e.what());
        return 1;
    }
}
