#include "stock_frontend_native.h"
#include "HoverBox.h"
#include "HoverInfo.h"
#include "LuaTable.h"
#include <algorithm>

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    explicit Mount(const char* assets) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* file:{"z_diff1.scd","lua.old","loc_US.scd","ui.scd","fonts.scd","textures.scd"}) {
            std::string path=file;
            if (path=="z_diff1.scd" || path=="textures.scd") path=std::string(assets)+"/"+file;
            DISK_GetFileSystem()->AddSearchPath(path.c_str(),"/",false);
        }
    }
    ~Mount() { DISK_SetFileSystem({}); }
};

void Desktop(ui::HoverBox& panel) {
    ui::HoverInfo info;
    info.title="Unit test";
    info.description="Scout";
    info.health=true;
    info.healthText="25/100";
    info.healthFill=.25f;
    info.shield=true;
    info.shieldText="10/20";
    info.shieldFill=.5f;
    info.rank=3;
    info.veterancy=true;
    info.rankFill=.75f;
    info.rankText="75/100";
    for (int group=1;group<=6;++group) {
        info.group=group;
        auto& row=panel.rows[group-1];
        Require(row.group && row.icon && row.casual && row.name && row.health &&
                row.healthBar && row.healthLabel,"desktop bindings");
        Require(panel.SetDesktop(info)==row.icon && row.name->style.text==info.title &&
                row.casual->style.text==info.description && row.healthLabel->style.text==info.healthText &&
                row.healthBar->style.fill==info.healthFill,"desktop values");
        for (auto& item:panel.rows) Require(item.group->visible==(&item==&row),"exclusive layout");
    }
    info.group=4;
    panel.SetDesktop(info);
    auto& full=panel.rows[3];
    Require(full.shieldLabel && full.shieldBar && full.shieldLabel->style.text==info.shieldText &&
            full.shieldBar->style.fill==info.shieldFill && full.vetBar && full.vetBar->style.fill==info.rankFill,
            "shield and veterancy layout");
    for (unsigned i=0;i<full.ranks.size();++i)
        Require(full.ranks[i] && full.ranks[i]->visible==(i<info.rank),"veterancy rank");
}

void Controller(ui::HoverBox& panel) {
    auto& pad=panel.pad;
    Require(pad.healthBar && pad.icon && pad.name,"controller unit");
    Require(pad.resource && pad.mass && pad.massLabel && pad.energy && pad.energyLabel &&
            pad.research && pad.researchLabel,"controller resources");
    Require(pad.count && pad.countLabel,"controller transport");
    for (auto* item:pad.ranks) Require(item,"controller rank");
}

void Test(stockfrontend::Context& context,bool controller,int width,int height) {
    auto& runtime=context.ui;
    runtime.host.width=width;
    runtime.host.height=height;
    std::string key;
    runtime.host.resolve=[&](const char* name) {
        key=ui::ScenePath(name,ui::SceneWindowSuffix().c_str(),controller,width,height,
            [](const char* path) { return !DISK_GetFileSystem()->Resolve(path).empty(); });
        return DISK_GetFileSystem()->Resolve(key.c_str());
    };
    runtime.textures.ClearPending();
    ui::HoverBoxHost host;
    host.Attach(runtime);
    host.lua=context.L;
    host.controller=controller;
    ui::ObjectiveController controls;
    LuaObject env;
    {
        ui::HoverBox panel(host,controls,env);
        Require(panel.Initialize(),"load hover_box");
        auto* scene=runtime.stack.Find("hover_box");
        Require(scene && scene==controls.secondary && !scene->visible,"initial visibility");
        Require(key.find(controller?(width>=1280?"360_hd":"360_sd"):"pc_hover_box")!=std::string::npos,
                "layout chosen");
        Require(LuaIsTable(LuaRawField(env,"Experience")),"experience script");
        auto& icons=runtime.textures.Names();
        auto icon=panel.iconRoot+"/uul0101.dds";
        Require(!DISK_GetFileSystem()->Resolve(icon.c_str()).empty() &&
                std::find(icons.begin(),icons.end(),icon)!=icons.end(),"unit icon");
        for (const auto& name:icons)
            Require(name.find("_h.dds")==std::string::npos && name.find("_d.dds")==std::string::npos,
                    "normal icons");
        std::printf("%s %zu layers %zu textures\n",key.c_str(),scene->Layers().size(),icons.size());
        if (controller) Controller(panel);
        else Desktop(panel);
        controls.secondaryAllowed=false;
        panel.Request(true);
        Require(!scene->visible && !controls.secondaryActive,"objective suppresses hover");
        controls.secondaryAllowed=true;
        panel.Request(true);
        Require(scene->visible && controls.secondaryActive,"hover visible");
        host.hidden=true;
        panel.Show(true);
        Require(!scene->visible && controls.secondaryActive,"hidden HUD");
        panel.Request(false);
        Require(!scene->visible && !controls.secondaryActive,"hover cleared");
        panel.Shutdown();
        Require(!controls.secondary && !runtime.stack.Find("hover_box"),"release hover scene");
    }
    Require(!env.State() && !lua_gettop(context.L),"release experience table");
    runtime.host.resolve={};
}
} // namespace

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount mount(argc>1?argv[1]:".");
        stockfrontend::Context context;
        Test(context,false,1280,720);
        Test(context,true,1280,720);
        Test(context,true,720,480);
        std::puts("stockhoverboxes passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockhoverboxes: %s\n",error.what());
        return 1;
    }
}
