#pragma once
#include "../src/moho/StockGameData.h"
#include "stock_frontend_native.h"
#include "../src/moho/LocalSaveMenus.h"
#include "../src/moho/UIDialog.h"

namespace stockfiles {
using namespace Moho;
using stockskirmish::Require;

struct Mount {
    explicit Mount(const char* gameData) {
        if (auto stock=Moho::StockGameData::Open()) {
            DISK_SetFileSystem(std::move(stock));
            return;
        }
        auto fs=DISK_CreateFileSystem({},".");
        for (auto* key:{"bp.scd","lua.old","loc_US.scd"}) fs->AddSearchPath(key,"/",false);
        for (auto* key:{"ui.scd","fonts.scd"})
            fs->AddSearchPath((std::string(gameData)+"/"+key).c_str(),"/",false);
        DISK_SetFileSystem(std::move(fs));
    }
    ~Mount() { DISK_SetFileSystem({}); }
};

struct Controls {
    ui::SceneRuntime& ui;
    ui::SceneDisplay& display;
    LocalSaveMenus& files;
    FrontendSkirmish* frontend=nullptr;
    ui::ListBox::Font rows{18,0,{}};

    void Click(ui::Scene& scene,const char* name,int row=-1) {
        auto* item=scene.Find(name);
        Require(item && item->enabled && item->visible,name);
        MauiEvent event;
        event.keyCode=1;
        event.x=float(item->rect.x0+item->rect.x1)/2;
        event.y=float(item->rect.y0+item->rect.y1)/2;
        if (row>=0) {
            auto* list=frontend?frontend->List(*item):files.List(*item);
            Require(list && row<list->Count(),"missing file list");
            list->font=&rows;
            list->EnsureVisible(unsigned(row));
            event.x=float(item->rect.x0+6);
            event.y=float(item->rect.y0)+(row-int(list->first)+.5f)*rows.height;
        }
        auto* hit=ui::PickSceneControl(display.scenes,int(event.x),int(event.y),false);
        auto* parent=hit;
        while (parent && parent!=item) parent=static_cast<ui::Element*>(parent->parent);
        Require(parent==item,"unreachable file control");
        for (auto type:{MET_ButtonPress,MET_ButtonRelease}) {
            event.type=type;
            if (frontend) frontend->Dispatch(*hit,event);
            else files.Dispatch(*hit,event);
        }
        if (frontend) frontend->Update(1.f/60);
        else ui.ticks.Update(1.f/60,&ui.stack);
    }
    ui::ListBox& Rows() {
        auto* scene=files.Current();
        Require(scene && scene->visible && files.Visible(),"inactive file manager");
        auto* list=files.List(*scene->Find("lb_manager"));
        Require(list && scene->Find("b_02") && (list->Count() || !scene->Find("b_02")->enabled),
                "empty lists must disable deletion");
        return *list;
    }
    void WriteName(const std::string& value) {
        auto* edit=files.Current()->Find("edit_name");
        Require(edit && ui.edits.Current()==edit,"missing save name focus");
        MauiEvent key;
        key.type=MET_Char;
        if (!edit->style.text.empty()) {
            key.keyCode=27;
            files.Dispatch(*edit,key);
        }
        for (unsigned char letter:value) {
            key.keyCode=letter;
            files.Dispatch(*edit,key);
        }
        Require(edit->style.text==value,"local name input");
        Click(*files.Current(),"b_01");
    }
    void Error() {
        auto& dialog=files.Dialog();
        Require(!files.LastError().empty() && dialog.IsOpen() && files.Visible(),"missing failure prompt");
        Click(*dialog.Current(),"b_1_1");
        Require(!dialog.IsOpen() && files.Visible(),"failed to dismiss prompt");
    }
};
} // namespace stockfiles
