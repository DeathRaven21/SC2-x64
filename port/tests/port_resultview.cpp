// The same PC result scene and shared painter as a live local skirmish.
// An unshown hardware window captures the completed rows and button states.
#include "terrain_frame_native.h"
#include "../src/moho/PostGameView.h"
#include "../src/moho/GameColors.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/UnitOverlay.h"
#include "gpg/PipelineState.h"

namespace resultview {
using namespace terrainframe;
using View=ui::PostGameView;
using Tab=View::Tab;
using Action=View::Action;
struct Files {
    Files(const char* data,const char* effects) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        auto* fs=DISK_GetFileSystem();
        fs->AddSearchPath("lua.old","/",false);
        for (auto* name:{"ui.scd","fonts.scd","maps.scd","textures.scd","z_diff1.scd"}) {
            std::string path=std::string(data)+"/"+name;
            fs->AddSearchPath(path.c_str(),"/",false);
        }
        fs->AddSearchPath(effects,"/",false);
    }
    ~Files() { DISK_SetFileSystem({}); }
};
struct Images {
    ResourceManager manager;
    CD3DDeviceResources device;
    D3DResourceCalls Options() {
        D3DResourceCalls c;
        c.resources=&manager;
        c.read=DISK_CopyFile;
        return c;
    }
    Images():device(Options()) { device.RegisterTextureFactories(); manager.Initialize(); }
};

unsigned Difference(const Snapshot& a,const Snapshot& b) {
    unsigned changes=0;
    for (std::size_t i=0;i<a.size();++i) changes+=a[i]!=b[i];
    return changes;
}

void Test(const char* base) {
    Display display;
    auto& device=display.Open();
    ScriptState vm;
    auto* L=vm.Get();
    RegisterDoScript(L);
    SkirmishSetup setup;
    setup.Load(L);
    auto* map=setup.FindMap("SC2_MP_001");
    Require(map!=nullptr,"Skirmish catalog");
    Images textures;
    Library library;
    draw::UnitOverlay overlay(library);
    auto& batch=overlay.Primitives();
    ui::ScenePainter painter(textures.device);
    View view(L,painter);
    if (!painter.Initialize(L) || !view.Load(width,height)) throw std::runtime_error(view.Error());
    auto control=[&](const char* key)->const ui::Element& {
        auto* e=view.Find(key);
        Require(e,key);
        return *e;
    };
    auto click=[&](const char* key) {
        const auto& e=control(key);
        auto& r=e.rect;
        Require(e.visible && r.y1<=int(height) && r.x1<=int(width),key);
        return view.Click((r.x0+r.x1)/2,(r.y0+r.y1)/2);
    };
    auto render=[&](const char* save=nullptr) {
        device.SetViewport({0,0,width,height,0,1});
        device.Clear(true,false,false,0xff142038,1,0);
        device.BeginScene();
        if (!view.Draw(batch,-1,-1,false)) throw std::runtime_error(view.Error());
        device.EndScene();
        device.GetPipelineState()->ClearTextures();
        Require(!IsWindowVisible(display.window),"Expected a hidden window");
        std::string path=save?std::string(base)+save:"";
        return Readback(device,device.GetHeadOutput(0).colors[0],save?path.c_str():nullptr);
    };
    ui::PostGameReport report;
    report.mapName=map->name;
    report.mapshot=map->mapshot;
    report.ticks=43214;
    report.victory=true;
    for (unsigned i=0;i<8;++i) {
        auto& p=report.players.emplace_back();
        p.army=i;
        p.faction=i%3;
        p.name=i?"AI "+std::to_string(i):"Player 1";
        p.team=i%2+1;
        p.color=GetGameColors().Primary(i,p.faction);
        p.won=i%2==0;
        p.fill=1.f-.1f*i;
        p.score=12000-1200*i;
        p.leaders=i?0:0x3fff;
        for (unsigned j=0;j<14;++j) p.values[j]=std::to_string(75*(8-i)*(j+1));
    }
    auto open=[&](bool replay) {
        if (!view.Open(report,replay)) throw std::runtime_error(view.Error());
        Require(view.Visible() && view.Section()==Tab::Summary,"Summary open");
    };
    open(false);
    auto summary=render(".summary.png");
    Require(control("btn_savereplay").rect.y0>=control("label_matchtime").rect.y1-4,
            "Replay button below map caption");
    auto victory=control("label_title_chat").style.text;
    Require(!victory.empty() && click("btn_savereplay")==Action::None && !control("btn_savereplay").enabled,
            "Unsupported replay stays disabled");
    Require(control("p1_name").style.text=="Player 1" && control("p8_score_val").style.text=="10800" &&
            control("g_player4").visible && !control("g_player5").visible &&
            !control("p8_mic").visible && !control("g_chat").visible,"Summary sides");
    Require(control("label_matchtime").style.text.find("01:12:01")!=std::string::npos,"Match time");
    Require(control("p1_teamcolor").style.textures[0].find("tc01.dds")!=std::string::npos,
            "Player palette");
    auto section=[&](const char* name,Tab target,const char* image) {
        Require(click(name)==Action::None && view.Section()==target && control(name).checked,name);
        auto picture=render(image);
        auto changed=Difference(picture,summary);
        std::printf("Tab %s pixels %u\n",name,changed);
        Require(changed>4096,"Tab did not repaint");
        return picture;
    };
    auto units=section("rb_units",Tab::Units,".units.png");
    Require(control("p8_un_name").style.text=="AI 7" && control("p8_un_name").visible &&
            control("p1_un_1").style.color!=control("p2_un_1").style.color,"Unit leaders");
    auto resources=section("rb_resources",Tab::Resources,".resources.png");
    auto research=section("rb_research",Tab::Research,".research.png");
    Require(units!=resources && resources!=research && research!=units,"Unique tabs");
    Require(click("rb_summary")==Action::None && render()==summary,"Tab roundtrip");
    report.players.resize(2);
    report.players.front().won=false;
    report.players.back().won=true;
    report.players.front().leaders=0;
    report.victory=false;
    open(true);
    Require(click("btn_savereplay")==Action::SaveReplay,"Replay request");
    Require(!control("g_player2").visible && control("p8_name").style.text=="Player 1","Second match");
    auto lost=render(".defeat.png");
    Require(control("label_title_chat").style.text!=victory && Difference(summary,lost)>2048,
            "Defeat repaint");
    view.Select(Tab::Units);
    Require(control("p1_un_1").style.color==control("p2_un_1").style.color &&
            !control("g_un_player3").visible,"Leader and row reset");
    Require(click("btn_quit")==Action::QuitToMenu,"Exit request");
    view.Close();
    Require(!view.Visible() && view.Click(200,75)==Action::None,"No input while closed");
    library.Verify();
}
} // namespace resultview

int main(int argc,char** argv) {
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        resultview::Files files(argv[1],argv[2]);
        resultview::Test(argv[3]);
        std::puts("PC result view passed");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"PC result view failed: %s\n",e.what());
        return 1;
    }
}
