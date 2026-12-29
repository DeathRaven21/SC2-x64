#include "stock_frontend_native.h"
#include "FrontendOptions.h"
#include "CameraConsole.h"
#include "CameraList.h"
#include "WorldViewSettings.h"
#include "UISceneScrollBar.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* name:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(name,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Test : stockfrontend::Context {
    Console console;
    ui::ListBox::Font rows{18.f,0,{}};
    GameDisplayHost::Context current{GameDisplayHost::Context::D3D9};
    FrontendOptions panel{console};
    OptionsMenu& options=panel.menu;
    FrontendSkirmish frontend{ui,exit,prefs,L,maps,launches};
    CameraList cameras;
    draw::CameraCommands cameraCommands{console,cameras};
    WorldViewConsole worldCommands{console};
    unsigned resets=0;
    Test() {
        ui.ticks.clock=[] { return 1.; };
        frontend.host.reverb=[](const char*) {};
        frontend.host.play=[](const char*,SoundHandle&) {};
        current.AddHead({nullptr,nullptr,false,{1280,720,0}});
        current.vertexProfile=4;
        current.pixelProfile=9;
        current.heads.front().samples={{2,0,"2x"},{4,3,"4x"}};
        panel.display.context=[this]() -> const GameDisplayHost::Context& { return current; };
        panel.display.reset=[this](const auto& next) { current=next;++resets; };
        panel.setup.settings.modes=[](unsigned,auto& modes) {
            modes={{1280,800,60},{1920,1080,60},{1920,1080,75}};
        };
        panel.setup.settings.adapterClass=[] { return 2u; };
        panel.setup.settings.maxAnisotropy=[] { return 8u; };
        panel.prepareList=[this](ui::ListBox& list) { list.font=&rows; };
        frontend.BindOptions(panel);
    }
    OptionsMenu::Option& Find(const std::string& key) {
        for (auto& value:options.values) if (value.key==key) return value;
        throw std::runtime_error("Missing option "+key);
    }
    void Click(ui::Element& item,int x,int y) {
        auto* hit=ui::PickSceneControl(display.scenes,x,y,false);
        if (hit!=&item) throw std::runtime_error("Expected "+item.name+", found "+(hit?hit->name:"none"));
        MauiEvent event;
        event.keyCode=1;
        event.x=float(x);
        event.y=float(y);
        event.type=MET_ButtonPress;
        frontend.Dispatch(item,event);
        event.type=MET_ButtonRelease;
        frontend.Dispatch(item,event);
        frontend.Update(1.f/60);
        Require(!lua_gettop(L),"balanced options Lua stack");
    }
    void Click(ui::Scene* scene,const char* name) {
        Require(scene && scene->active && scene->visible,"options scene visible");
        auto* e=scene->Find(name);
        if (!e || !e->visible || !e->enabled) throw std::runtime_error(std::string("Unavailable ")+name);
        Click(*e,(e->rect.x0+e->rect.x1)/2,(e->rect.y0+e->rect.y1)/2);
    }
    void Pick(ui::Scene* scene,const char* name,const char* key,int row) {
        auto& value=Find(key);
        Click(scene,name);
        Require(options.dropdownOwner==value.label && options.list && options.list->visible,"options dropdown");
        auto& item=*options.list;
        auto* list=frontend.List(item);
        Require(list && list->font && list->Count()==int(value.choices.size()) && row<list->Count(),"stock choices");
        Require(list->items[row]==value.choices[row].text,"choice label");
        int y=int(item.rect.y0+(row+.5f)*(list->font->height+list->Leading()));
        Require(list->Row(float(y))==row,"choice position");
        Click(item,(item.rect.x0+item.rect.x1)/2,y);
        Require(!options.dropdownOwner && !item.visible && value.index==row && value.changed &&
                value.label->style.text==list->items[row],"applied dropdown selection");
    }
    void Open() {
        Click(frontend.main.menu,"rb_options");
        Require(options.active && options.menu->visible && !options.advanced->visible &&
                !options.BindingsVisible(),"open stock PC options");
    }
    void Controls() {
        const auto& zoom=cameras.Defaults().settings.zoomAmount;
        const auto& edge=WorldViewSettings::screenEdgeScrollView;
        Require(zoom==.4f && edge,"initial camera and world settings");
        Open();
        Click(options.menu,"controls_1_rightarr");
        Require(Find("wheel_sensitivity").number==45,"wheel step");
        Pick(options.menu,"controls_2_btn","screen_edge_pans_main_view",0);
        Click(options.menu,"b_cancel");
        Require(!options.active && !options.menu->visible && edge && zoom==.4f,"cancel without apply");
        Open();
        Require(Find("wheel_sensitivity").number==40 && Find("screen_edge_pans_main_view").index==1,
                "cancel discards changes");
        Click(options.menu,"controls_2_btn");
        Require(panel.Escape() && !options.dropdownOwner && options.active,"escape dropdown");
        Click(options.menu,"controls_1_rightarr");
        Pick(options.menu,"controls_2_btn","screen_edge_pans_main_view",0);
        Click(options.menu,"b_accept");
        Require(!options.active && !edge && zoom==.45f,"accepted user console commands");
        Require(prefs.ReadInt("profile.profiles.1.options.wheel_sensitivity",0)==45 &&
                prefs.ReadInt("profile.profiles.1.options.screen_edge_pans_main_view",-1)==0,"saved controls");
        Open();
        Require(Find("wheel_sensitivity").number==45 && !Find("screen_edge_pans_main_view").index,
                "saved values reloaded");
        Click(options.menu,"controls_5_btn");
        Require(Find("wheel_sensitivity").number==40 && Find("screen_edge_pans_main_view").index==1,
                "reset controls");
        Require(panel.Escape() && !options.active && !panel.Escape(),"escape stock options");
        std::puts("options controls passed");
    }
    void Video() {
        const unsigned previousResets=resets;
        Open();
        Click(options.menu,"btn_interface");
        Require(options.tabs[1]->visible && !options.tabs[0]->visible,"interface tab");
        auto* cursor=options.menu->Find("interface_5_btn");
        Require(cursor && !cursor->enabled,"windowed cursor lock");
        Click(options.menu,"btn_sound");
        Require(options.tabs[2]->visible && !options.tabs[1]->visible,"sound tab");
        Click(options.menu,"btn_video");
        Require(options.tabs[3]->visible && !options.tabs[2]->visible,"video tab");
        Pick(options.menu,"video_1_btn","primary_adapter",2);
        Pick(options.menu,"video_3_btn","fidelity_presets",0);
        Require(Find("model_detail").choices[Find("model_detail").index].number==1 &&
                Find("texture_level").choices[Find("texture_level").index].number==2,
                "preset updates advanced settings");
        Click(options.menu,"video_5_btn");
        Require(!options.menu->visible && options.advanced->visible,"advanced panel");
        Pick(options.advanced,"videoadv_6_btn","anisotropic_filtering",1);
        Require(Find("fidelity_presets").index==4,"advanced video selects Custom");
        Pick(options.advanced,"videoadv_5_btn","antialiasing",2);
        Pick(options.advanced,"videoadv_7_btn","vsync",0);
        Click(options.advanced,"b_accept");
        Require(options.menu->visible && !options.advanced->visible,"advanced return");
        Click(options.menu,"b_accept");
        auto& head=current.heads.front();
        // The display host receives three updates during a single Apply.
        // Each builds on the last pending mode, including the packed 4x choice.
        Require(!options.active && resets==previousResets+3 && !current.vsync && head.fullscreen &&
                head.mode.width==1920 && head.mode.height==1080 && head.mode.refresh==60 &&
                head.sampleType==4 && head.sampleQuality==3,"simulated adapter, AA and vsync");
        Require(prefs.ReadString("profile.profiles.1.options.primary_adapter","")=="1920,1080,60" &&
                prefs.ReadInt("profile.profiles.1.options.antialiasing",0)==131 &&
                prefs.ReadInt("profile.profiles.1.options.anisotropic_filtering",0)==2,"saved video");
        std::puts("options video passed");
    }
    void Bindings() {
        Open();
        Click(options.menu,"btn_controls");
        Script(R"lua(
local mapper=import('/lua/keymap/keymapper.lua')
local a=mapper.GetKeyActions(false)
local b=mapper.GetKeyLookup()
assert(type(a)=='table' and next(a),'actions')
assert(type(b)=='table' and next(b),'lookup')
)lua");
        Click(options.menu,"controls_4_btn");
        std::printf("bindings %d\n",options.keyCount);
        Require(options.BindingsVisible() && options.keyCount>12,"key binding rows");
        Click(options.layout,"scrollbar_down");
        Require(options.keyOffset==1,"binding scroll");
        Click(options.layout,"b_ok");
        Require(!options.BindingsVisible() && options.active,"return from bindings");
        Click(options.menu,"b_cancel");
    }
    void Reopen() {
        auto& head=current.heads.front();
        head.fullscreen=false;
        head.mode={1280,720,0};
        panel.setup.allowAdapterOptions=false;
        Require(frontend.Initialize(),"second frontend initialization");
        const unsigned previousResets=resets;
        Open();
        Require(Find("wheel_sensitivity").number==45 && Find("vsync").index==0 &&
                Find("antialiasing").index==2 && Find("anisotropic_filtering").index==1,
                "saved choices after frontend restart");
        for (auto* name:{"primary_adapter","secondary_adapter"}) {
            auto& item=Find(name);
            Require(item.choices.size()==1 && item.choices.front().key=="overridden","fixed adapters");
        }
        Script("UIShowKeyBindings()");
        Require(options.BindingsVisible() && panel.Escape() && !options.BindingsVisible(),
                "escape keyboard bindings");
        Click(options.menu,"btn_video");
        Click(options.menu,"video_5_btn");
        Require(panel.Escape() && options.menu->visible && !options.advanced->visible,"escape advanced video");
        Require(panel.Escape() && !options.active && resets==previousResets,"fixed renderer unchanged");
        std::puts("fixed window and saved options passed");
    }
    void Run() {
        std::setvbuf(stdout,nullptr,_IONBF,0);
        auto before=ui.actions.Size();
        Require(frontend.Initialize(),"stock options initialization");
        Require(options.menu && options.advanced && options.layout,"stock options panels");
        std::printf("panels %zu options %zu\n",display.scenes.size(),options.values.size());
        Require(options.values.size()==51 && !prefs.HasFile() && !panel.Escape(),"options catalog");
        Controls();
        Video();
        Bindings();
        frontend.Shutdown();
        Require(ui.actions.Size()==before && display.scenes.empty(),"remove options panels");
        Reopen();
        frontend.Shutdown();
        Require(!options.menu && !options.layout && !options.advanced && display.scenes.empty() &&
                ui.actions.Size()==before && !lua_gettop(L) && !prefs.HasFile(),"options teardown");
    }
};
} // namespace
int main() {
    try {
        Mount mount;
        Test test;
        test.Run();
        std::puts("stockoptions passed");
        return 0;
    } catch (const std::exception& err) {
        std::fprintf(stderr,"stockoptions: %s\n",err.what());
        return 1;
    }
}
