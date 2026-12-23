#pragma once
#include "stock_local_files.h"
#include "stock_replay_session.h"

namespace stockreplay {
namespace detail {
// Exercise the title's externally owned dialog, including dismissing a
// failed replay without dropping the browser underneath it.
struct Title : stockfrontend::Context {
    DialogHost prompts;
    UIDialog dialog{prompts};
    LocalSaveMenus files{ui,L,launches,&dialog};
    FrontendSkirmish frontend{ui,exit,prefs,L,maps,launches};
    stockfiles::Controls controls{ui,display,files,&frontend};

    Title() {
        ui.ticks.clock=[] { return 1.; };
        frontend.host.reverb=[](const char*) {};
        frontend.host.play=[](const char*,SoundHandle&) {};
        auto& main=frontend.mainHost;
        prompts.load=main.load;
        prompts.remove=main.remove;
        prompts.unbind=main.unbind;
        prompts.focus=main.focus;
        prompts.focused=[this] { return ui.ticks.focus; };
        prompts.raise=[this](ui::Scene* scene) { ui.stack.Raise(scene); };
        prompts.bind=[this](const char* key,DialogAction action) {
            ui.actions.Bind(key,[this,action](auto&,const auto& event,const auto&) {
                return dialog.Dispatch(action,event);
            });
        };
        frontend.host.BindDialog(dialog);
        main.dialogVisible=[this] { return dialog.IsOpen(); };
        main.closeDialog=[this] { dialog.SetVisible(false); };
        files.Bind(frontend);
        files.BindReplays(frontend);
    }

    void Escape() {
        if (dialog.IsOpen()) dialog.SetVisible(false);
        else if (files.Visible()) controls.Click(*files.Current(),"b_03");
    }

    void Select(const std::string& label) {
        auto& list=controls.Rows();
        auto row=std::find(list.items.begin(),list.items.end(),label);
        Require(row!=list.items.end(),"replay name missing");
        controls.Click(*files.Current(),"lb_manager",int(row-list.items.begin()));
        Require(files.Current()->Find("edit_name")->style.text==label,"replay row selection");
        controls.Click(*files.Current(),"b_01");
    }

    std::unique_ptr<LocalReplay> Exercise(const std::string& name) {
        auto base=ui.actions.Size();
        Require(frontend.Initialize(),"initialize replay title");
        auto& menu=*frontend.main.menu;
        controls.Click(menu,"rb_extras");
        controls.Click(menu,"rb_replays");
        auto& list=controls.Rows();
        Require(!files.Current()->Find("edit_name")->visible && !ui.edits.Current(),"read-only browser");
        if (name.empty()) {
            Require(list.Count()==0 && !files.Current()->Find("b_01")->enabled,"empty replay list");
        } else {
            Require(list.Count()==4 && files.Current()->Find("b_01")->enabled,"local replay list");
            Require(std::find(list.items.begin(),list.items.end(),"Midpoint")!=list.items.end(),
                    "display unique replay stem");
            Select("Taken");
            Require(dialog.IsOpen() && !files.TakeReplay(),"malformed input accepted");
            Escape();
            Require(!dialog.IsOpen() && files.Visible(),"return from replay dialog");
            Select("Taken");
            controls.Error();
        }
        Escape();
        Require(frontend.main.active && !dialog.IsOpen() && !files.Visible() &&
                !files.TakeReplay() && !launches.Pending(),"close browser to title");
        if (!name.empty()) {
            // Both menus register the same button aliases. A save browser
            // round trip must leave the correct replay callbacks installed.
            controls.Click(menu,"rb_skirmish");
            controls.Click(menu,"rb_loadsavedgame");
            Require(controls.Rows().Count()==0,"replays appeared as saves");
            Escape();
            controls.Click(menu,"rb_extras");
            controls.Click(menu,"rb_replays");
            Require(controls.Rows().selected==-1,"reopen retained a selection");
            Select(name);
        }
        auto result=files.TakeReplay();
        Require(bool(result)==!name.empty() && !files.TakeReplay() && files.TakeLoad().empty() &&
                !files.Visible() && !dialog.IsOpen() && !launches.Pending(),"take replay once");
        frontend.Shutdown();
        // UIDialog releases the normal dialog. The external title host
        // owns the separate tutorial alias in this shared runtime.
        if (ui.stack.Find("tutorial_dialog")) ui.stack.Remove("tutorial_dialog");
        Require(display.scenes.empty(),"replay title scenes");
        Require(ui.actions.Size()==base,"replay title action bindings");
        Require(!prefs.HasFile(),"replay title profile");
        Require(!lua_gettop(L),"replay title Lua balance");
        std::printf("replay title selected %s\n",name.empty()?"<none>":name.c_str());
        return result;
    }
};
} // namespace detail

inline std::unique_ptr<LocalReplay> Browse(const char* gameData,const char* name) {
    stockfiles::Mount mount(gameData);
    detail::Title title;
    return title.Exercise(name);
}
} // namespace stockreplay
