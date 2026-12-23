#include "stock_frontend_native.h"
#include "HudTooltip.h"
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
