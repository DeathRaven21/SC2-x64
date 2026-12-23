#include "stock_frontend_native.h"
#include "HudTooltip.h"
#include "HudTipInput.h"
#include "ConstructionTip.h"
#include <cstring>

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* path:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(path,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};

void CheckEvents(stockfrontend::Context& context,ui::HudTooltip& tip,bool direct) {
    auto& runtime=context.ui;
    auto* top=runtime.stack.Load("test_top","hud");
    auto* builders=runtime.stack.Load("test_idle","hud_idle_builders");
    auto* build=runtime.stack.Load("test_production","construction");
    Require(top && builders && build,"HUD tooltip owners");
    {
        ui::HudTipInput pointer(context.L,direct?nullptr:&runtime,tip,1280,720);
        struct Item { ui::Scene* owner;const char* button;const char* key; };
        const Item items[]{
            {top,"b_research","access_research"},
            {top,"b_mass_tooltip","available_mass"},
            {top,"b_energy_tooltip","available_energy"},
            {top,"b_unitcap_tooltip","unit_cap"},
            {builders,"btn_acu","acu_select"},
            {builders,"btn_eng","idle_engineers"},
            {builders,"btn_land","idle_landfactories"},
            {builders,"btn_air","idle_airfactories"},
            {builders,"btn_sea","idle_seafactories"},
            {builders,"btn_special","idle_expfactories"},
            {build,"repeat_queue","repeat_queue"},
            {build,"pause_queue","pause_queue"}
        };
        for (auto& item:items) {
            auto* button=item.owner->Find(item.button);
            Require(button,"Missing tooltip owner");
            std::string label=LOC(context.L,runtime.scripts.Text(item.key,"tooltips").c_str());
            Require(!label.empty(),"Missing tooltip text");
            button->enabled=true;
            pointer.Update(button,true,.5f);
            Require(!tip.requested && !tip.scene->visible,"Premature or stale HUD tip");
            pointer.Update(button,true,.25f);
            Require(tip.requested && tip.scene->visible && tip.label && tip.label->style.text==label &&
                    tip.group==tip.scene->Find("ttip_simple") && tip.group->skipHit && tip.opacity==.25f,
                    "Timed HUD tip");
            pointer.Update(button,true,.5f);
            Require(tip.opacity==.75f,"HUD tip restarted while stationary");
        }
        pointer.Update(nullptr,true,.5f);
        Require(!tip.requested && !tip.scene->visible && tip.fade==0,"Pointer exit");
        auto* research=top->Find("b_research");
        research->enabled=false;
        pointer.Update(research,true,1);
        Require(!tip.requested,"Disabled button tooltip");
        pointer.Update(nullptr,true,0);
        research->enabled=true;
        pointer.Update(research,true,.5f);
        pointer.Update(nullptr,true,.5f);
        pointer.Update(research,true,.5f);
        Require(!tip.requested,"Re-entry restarts delay");
        pointer.Update(research,true,.25f);
        Require(tip.requested,"Re-entry tip");
        pointer.Update(research,false,1);
        Require(!tip.requested,"Display Tooltips preference");
        pointer.Update(research,true,.75f);
        Require(tip.requested,"Re-enabled PC tooltip");
        pointer.Update(nullptr,true,0);
    }
    runtime.stack.Remove("test_production");
    runtime.stack.Remove("test_idle");
    runtime.stack.Remove("test_top");
    Require(ui::SceneRuntime::Current()==&runtime && !lua_gettop(context.L),"HUD tooltip runtime release");
    std::printf("PC tooltip events 12 controls, %s launch\n",direct?"direct":"title");
}

void Test(stockfrontend::Context& context,bool controller) {
    auto& runtime=context.ui;
    const auto actions=runtime.actions.Size();
    ui::HudTooltipHost host;
    host.Attach(runtime);
    host.lua=context.L;
    host.controller=controller;
    host.measure=[](const ui::Element& label,const char* text) {
        Require(!label.style.font.empty(),"tooltip font");
        return float(std::strlen(text))*5.5f;
    };
    ui::HudTooltip tip(host);
    Require(tip.Initialize(),"tooltip initialize");
    if (controller) {
        tip.Show(true);
        Require(!tip.scene && !tip.requested && !runtime.stack.Find("hud_tip"),"controller omits PC tooltip");
    } else {
        auto* scene=runtime.stack.Find("hud_tip");
        Require(scene && scene==tip.scene && !scene->visible,"tooltip layer");
        Require(tip.group && tip.group==scene->Find("ttip_bg") && tip.label,"caption group");
        Require(tip.closeButton && tip.closeGroup && !tip.closeGroup->visible,"close prompt");
        tip.UseLarge();
        Require(tip.label && tip.active && tip.closeGroup->visible,"objective tooltip");
        tip.UseSimple();
        Require(tip.group && tip.label && tip.group->visible && !tip.active,"simple tooltip");
        int width=tip.label->rect.x1-tip.label->rect.x0;
        int right=tip.current.bounds.x1;
        tip.SetText("X");
        tip.Fit();
        Require(tip.current.bounds.x1==right+5-width,"simple label measured");
        ui::Element anchor;
        anchor.rect={300,220,380,270};
        tip.Move(anchor,3,-12);
        Require(tip.group->rect.x0==303 && tip.group->rect.y0==208 && tip.group->skipHit,"anchor offset");
        tip.Show(true);
        tip.Update(.25f);
        Require(tip.opacity==.25f && scene->visible && tip.requested,"visible tooltip");
        host.hidden=true;
        tip.Show(true);
        Require(!scene->visible && tip.requested && !tip.fade,"hidden HUD");
        host.hidden=false;
        ui::ConstructionTip data;
        data.title="Scout";
        data.role="Recon";
        data.energy="150";
        data.shortEnergy=true;
        data.mass="50";
        data.time="00:13";
        tip.SetBuild(data,0xffff1020);
        Require(tip.BuildVisible() && !tip.closeGroup->visible,"construction group");
        for (auto* item:tip.costs) Require(item,"construction fields");
        Require(tip.costs[2]->style.color==0xffffffff && tip.costs[3]->style.color==0xffff1020,
                "cost colors");
        data.titleOnly=true;
        tip.SetBuild(data,0xffffffff);
        Require(!tip.BuildVisible() && tip.label->style.text=="Scout","transport title");
        tip.Show(true);
        Require(runtime.actions.Dispatch(*tip.closeButton,MauiEvent{},"CloseRequest","") &&
                !tip.requested && !scene->visible,"close request");
        CheckEvents(context,tip,false);
        CheckEvents(context,tip,true);
        std::printf("hud_tip %zu layers\n",scene->Layers().size());
    }
    tip.Shutdown();
    Require(!runtime.stack.Find("hud_tip") && runtime.actions.Size()==actions && !lua_gettop(context.L),
            "tooltip release");
}
} // namespace

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount mount;
        stockfrontend::Context context;
        Test(context,false);
        Test(context,true);
        std::puts("stockhudtooltip passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockhudtooltip: %s\n",error.what());
        return 1;
    }
}
