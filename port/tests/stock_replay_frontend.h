#pragma once
#include "stock_local_files.h"
#include "stock_replay_session.h"
#include "../src/moho/LocalSaveSlots.h"
#include <filesystem>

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

    void Pick(const std::string& label) {
        auto& list=controls.Rows();
        auto row=std::find(list.items.begin(),list.items.end(),label);
        Require(row!=list.items.end(),"replay name missing");
        controls.Click(*files.Current(),"lb_manager",int(row-list.items.begin()));
        Require(files.Current()->Find("edit_name")->style.text==label,"replay row selection");
    }
    void Select(const std::string& label) {
        Pick(label);
        controls.Click(*files.Current(),"b_01");
    }

    // Work exclusively on copies created here. Use a private rename as the
    // recycle service, including on machines where the bin is unavailable.
    void ExerciseChanges(const std::string& source) {
        namespace fs=std::filesystem;
        const std::string base="Recycled Example.SC2Replay",dlc=base+"DLC";
        LocalReplay original;
        Require(original.Open(source) && !fs::exists(base) && !fs::exists(dlc) &&
                !fs::exists(base+".stale") && !fs::exists(base+".recycled"),"private replay input");
        Require(fs::copy_file(source,base) && fs::copy_file(source,dlc),"copy replay pair");
        // A renamed base recording must not become an editable DLC entry.
        Moho::LocalReplaySlots slots;
        std::vector<std::string> rows;
        Require(slots.Scan(rows,true) && !slots.Editable(base) && !slots.Editable(dlc),
                "wrong-mode replay editable");
        Require(slots.Scan(rows,false) && !slots.Editable(dlc) && slots.Editable(base),
                "active replay missing");
        auto prior=slots.Editable(base);
        unsigned progress=0,removed=0;
        // These are private test copies. Preserve the original no-replace
        // behavior without relying on a platform header from another test.
        auto moveCopy=[](const fs::path& from,const fs::path& to) {
            std::error_code error;
            if (fs::exists(to,error) || error) return false;
            fs::rename(from,to,error);
            return !error;
        };
        files.SetStatusFrame([&](bool saving) {
            auto* text=dialog.Current()?dialog.Current()->Find("t_dialog"):nullptr;
            Require(!saving && dialog.IsOpen() && files.ReplaysVisible() && text && text->visible &&
                    !text->style.text.empty() && text->style.text.find("<LOC ")==std::string::npos,
                    "replay loading feedback");
            ++progress;
        });
        files.SetRecycleBin([&](const std::wstring& path) {
            ++removed;
            return fs::path(path)==fs::absolute(base) && moveCopy(path,path+L".recycled");
        });
        auto open=[&] {
            auto& menu=*frontend.main.menu;
            controls.Click(menu,"rb_extras");
            controls.Click(menu,"rb_replays");
            Require(files.ReplaysVisible() && !dialog.IsOpen(),"open recording list");
        };
        auto remove=[&] {
            Pick("Recycled Example");
            controls.Click(*files.Current(),"b_02");
            Require(dialog.IsOpen() && files.ReplaysVisible(),"replay removal prompt");
        };
        Require(frontend.Initialize(),"replay management title");
        frontend.host.dlcAvailable=true;
        frontend.front.dlcEnabled=false;
        open();
        Require(!files.DLC(),"base replay mode");
        auto count=controls.Rows().Count();
        remove();
        controls.Click(*dialog.Current(),"b_2_2");
        Require(!dialog.IsOpen() && fs::exists(base) && !removed,"cancel replay removal");
        remove();
        Require(moveCopy(base,base+".stale") && fs::copy_file(source,base),
                "change recording between selection and answer");
        unsigned staged=0;
        std::string error;
        Require(!slots.Replace(prior,[&](const std::string&,std::string&) {
            ++staged;
            return false;
        },error) && !staged,"stale replay reached the writer");
        controls.Click(*dialog.Current(),"b_1_2");
        controls.Error();
        Require(!removed && fs::exists(base),"stale replay removal");
        Escape();
        open();
        remove();
        controls.Click(*dialog.Current(),"b_1_2");
        Require(removed==1 && !dialog.IsOpen() && !fs::exists(base) && fs::exists(dlc) &&
                !fs::exists(base+".writing") && controls.Rows().Count()==count-1,"remove exact replay");
        Escape();
        frontend.front.dlcEnabled=true;
        open();
        Require(files.DLC(),"DLC replay mode");
        Pick("Recycled Example");
        controls.Click(*files.Current(),"b_02");
        controls.Error();
        Require(files.Visible() && fs::exists(dlc) && removed==1,"renamed replay rejected in place");
        Escape();
        frontend.front.dlcEnabled=false;
        open();
        Select(source.substr(0,source.rfind('.')));
        auto result=files.TakeReplay();
        Require(result && result->beats==original.beats && progress==1 && !dialog.IsOpen() &&
                !files.Visible(),"reopen exact remaining stream");
        frontend.Shutdown();
        if (ui.stack.Find("tutorial_dialog")) ui.stack.Remove("tutorial_dialog");
        Require(display.scenes.empty() && !lua_gettop(L),"replay management cleanup");
        std::puts("Replay removal cancel, stale row, hidden DLC collision and opening progress passed");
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
            Require(!files.DLC() && list.Count()==3 && files.Current()->Find("b_01")->enabled,
                    "base replay list");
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
            const bool dlc=Moho::LocalReplaySlots::Matches(name,true);
            frontend.host.dlcAvailable=true;
            frontend.front.dlcEnabled=dlc;
            controls.Click(menu,"rb_extras");
            controls.Click(menu,"rb_replays");
            Require(controls.Rows().selected==-1 && files.DLC()==dlc &&
                    controls.Rows().Count()==(dlc?1:3),"reopened replay mode or selection");
            Select(name.substr(0,name.rfind('.')));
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
