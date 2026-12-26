#include "LocalSaveMenus.h"
#include "FrontendFileMenus.h"
#include "FrontendSkirmish.h"
#include "LocalReplay.h"
#include "LocalSaveSlots.h"
#include "UISceneEdit.h"
#include "UserOptions.h"
#include "gpg/Str.h"
#include <map>
#include <utility>

namespace Moho {
struct LocalSaveMenus::Data final : UserDirectories, SpecialFileSearch {
    lua_State* lua;
    SpecialDirectories paths{*this,{}};
    SpecialFileServices storage{paths,*this};
    using Kind=LocalSaveSlots::Kind;
    LocalSaveSlots slots;
    Kind mode=Kind::Skirmish;
    std::vector<std::string> names;
    std::size_t remaining=0;
    std::wstring extension,profile;
    std::string error,saved,load;
    std::vector<std::string> replayNames;
    std::unique_ptr<LocalReplay> playback;
    ReplayCheck checkReplay;
    Write write;
    Read read,campaignRead;
    FrontendFileMenus files;

    // Project one virtual profile for SaveLoadRows. Only a validated row
    // from this scan can resolve to a local filename.
    bool Documents(std::wstring&) const override { return false; }
    void Create(const std::wstring&) const override {}
    Handle First(const wchar_t* pattern,Entry& out) override {
        std::wstring query=pattern;
        if (query==L"savegames\\*") {
            profile=gpg::STR_Utf8ToWide(GetUserProfileName(lua).c_str());
            out={true,profile};
            return 1;
        }
        extension=L"."+gpg::STR_Utf8ToWide(paths.SaveExtension(mode==Kind::Campaign).c_str());
        if (query!=L"savegames\\"+profile+L"\\*"+extension) return invalid;
        // The PC control reads each profile's vector in reverse.
        remaining=names.size();
        return Next(2,out)?2:invalid;
    }
    bool Next(Handle handle,Entry& out) override {
        if (handle!=2 || !remaining) return false;
        auto& name=names[--remaining];
        out={false,std::wstring(name.begin(),name.end())+extension};
        return true;
    }
    unsigned LastError() override { return 18; }
    void Close(Handle) override {}

    Data(ui::SceneRuntime& ui,lua_State* state,SessionLaunchQueue& queue,UIDialog* dialog)
        : lua(state),files(ui,state,queue,storage,dialog) {
        files.saveHost.requestPause=[this](bool active) { if (!active) write={}; };
        files.save.input.erase={};
        files.save.input.load=[this](const std::string& stem) { Select(stem); };
        files.save.input.save=[this](const std::string& stem) { Store(stem); };
    }
    void Fail(std::string message) {
        error=std::move(message);
        DialogRequest request;
        request.text=error.c_str();
        request.labels[0]="OK";
        files.Dialog().Show(request);
    }
    void Hide() {
        if (files.saves.Active()) files.saves.Activate(false);
        write={};
    }
    bool ReplaysVisible() const {
        auto* scene=files.replays.Current();
        return scene && scene->visible;
    }
    void ReplayRows(ui::ListBox& list) {
        list.Clear();
        // PC lists use the stem. Disambiguate two recordings with the same
        // stem by keeping their extension, never by guessing the DLC mode.
        auto key=[](const std::string& name) {
            return gpg::STR_ToLower(name.substr(0,name.rfind('.')).c_str());
        };
        std::map<std::string,unsigned> counts;
        for (const auto& name:replayNames) ++counts[key(name)];
        for (const auto& name:replayNames) {
            auto text=counts[key(name)]==1?name.substr(0,name.rfind('.')):name;
            list.Append(text.c_str());
        }
    }
    void ShowReplays(bool visible) {
        if (!visible) {
            if (ReplaysVisible()) files.replays.Activate(false);
            return;
        }
        if (files.saves.Active() || !load.empty() || playback) return;
        error.clear();
        if (!ListLocalReplays(replayNames)) return Fail("Could not list local replays.");
        files.OpenReplay(1);
        if (!ReplaysVisible()) return Fail("Could not open the replay browser.");
        auto* scene=files.replays.Current();
        if (auto* button=scene->Find("b_02")) button->enabled=false;
        if (auto* label=scene->Find("label_b02")) label->style.color=0xff8699abu;
        if (auto* accept=scene->Find("b_01")) accept->enabled=!replayNames.empty();
    }
    void SelectReplay() {
        if (!ReplaysVisible() || files.replays.Mode()!=1 || files.Dialog().IsOpen()) return;
        auto row=unsigned(files.replays.list.Selected());
        if (row>=replayNames.size()) return;
        auto stream=std::make_unique<LocalReplay>();
        // A manual Save Replay may end on any complete advance. The world
        // stops its initial frame loop at the end of the recorded stream.
        if (!stream->Open(replayNames[row]) || (checkReplay && !checkReplay(*stream))) {
            auto& loc=files.replayHost.localize;
            auto message=loc?loc("replay_menu","replay_failed"):std::string{};
            return Fail(message.empty()?"Could not load this replay.":message);
        }
        playback=std::move(stream);
        error.clear();
        ShowReplays(false);
    }
    bool Open(bool saving,bool campaign,Write backend={},bool dlc=false) {
        if (!load.empty() || playback || ReplaysVisible()) return false;
        if (files.saves.Active()) Hide();
        error.clear();
        mode=campaign?Kind::Campaign:Kind::Skirmish;
        using List=LocalSaveSlots::List;
        auto list=saving?List::Write:dlc?List::LoadDLC:List::Load;
        if (!slots.Scan(names,mode,list)) {
            error="Could not list local saves.";
            return false;
        }
        write=std::move(backend);
        files.OpenSaved(saving?0:1,campaign);
        auto* scene=files.saves.Current();
        if (!scene || !files.saves.Active()) {
            write={};
            error="Could not open the game file manager.";
            return false;
        }
        if (auto* button=scene->Find("b_02")) button->enabled=false;
        if (auto* label=scene->Find("label_b02")) label->style.color=0xff8699abu;
        if (auto* accept=scene->Find("b_01")) accept->enabled=saving || !names.empty();
        if (saving) if (auto* edit=scene->Find("edit_name")) {
            auto box=ui::EditBox(*edit);
            box.SetText(slots.Suggest());
            box.SelectAll();
        }
        return true;
    }
    void Store(const std::string& stem) {
        if (!write || files.saves.Mode()!=0 || !files.saves.Active()) return;
        auto file=stem+".sav";
        if (!ValidSaveSlot(file)) return Fail("Use letters, numbers, - or _ for a new save name.");
        if (!slots.Available(file)) return Fail("Choose a new name.");
        std::string message;
        if (!write(file,message) || LocalSaveSlots::Inspect(file)!=mode)
            return Fail(message.empty()?"Could not save the game.":message);
        saved=std::move(file);
        error.clear();
        Hide();
    }
    void Select(const std::string& stem) {
        if (files.saves.Mode()!=1 || !files.saves.Active()) return;
        auto file=slots.Selected(stem,mode);
        if (file.empty()) return Fail("Save is no longer available.");
        // SaveLoadManager::Load (0xc8d9d0) deactivates only on success.
        const auto& reader=mode==Kind::Campaign?campaignRead:read;
        if (reader && !reader(file)) {
            auto text=files.saveHost.localize("save_load_menu","InvalidFormat");
            if (text.empty() || text=="InvalidFormat") text="\"%s\" is not a valid savegame";
            return Fail(gpg::STR_Printf(text.c_str(),stem.c_str(),""));
        }
        load=std::move(file);
        error.clear();
        Hide();
    }
};

LocalSaveMenus::LocalSaveMenus(ui::SceneRuntime& ui,lua_State* state,SessionLaunchQueue& queue,
                               UIDialog* shared)
    : data(std::make_unique<Data>(ui,state,queue,shared)) {}
LocalSaveMenus::~LocalSaveMenus()=default;
void LocalSaveMenus::SetSkirmishReader(Read read) { data->read=std::move(read); }
void LocalSaveMenus::SetCampaignReader(Read read) { data->campaignRead=std::move(read); }

void LocalSaveMenus::Bind(FrontendSkirmish& frontend) {
    auto& main=frontend.mainHost;
    auto saved=std::move(main.savedGames);
    auto resume=std::move(main.resume);
    auto replays=std::move(main.replays);
    frontend.BindFiles(data->files);
    main.resume=std::move(resume);
    main.replays=std::move(replays);
    main.savedGames=[this,&frontend,prior=std::move(saved)](int mode,bool campaign,bool visible) {
        if (campaign || mode!=1) {
            if (prior) prior(mode,campaign,visible);
        } else if (!visible) Close();
        else if (!OpenLoad(false,frontend.host.dlcAvailable && frontend.front.dlcEnabled) &&
                 !data->error.empty()) data->Fail(data->error);
    };
}

void LocalSaveMenus::BindReplays(FrontendSkirmish& frontend,ReplayCheck check) {
    data->checkReplay=std::move(check);
    auto& host=data->files.replayHost;
    host.refreshList=[this](ui::ListBox& list) { data->ReplayRows(list); };
    host.loadReplay=[this](const std::string&) { data->SelectReplay(); };
    host.saveReplay={};
    host.deleteReplay={};
    auto& action=frontend.mainHost.replays;
    action=[this,prior=std::move(action)](int mode,bool visible) {
        if (mode==1) data->ShowReplays(visible);
        else if (prior) prior(mode,visible);
    };
}
std::unique_ptr<LocalReplay> LocalSaveMenus::TakeReplay() { return std::move(data->playback); }

bool LocalSaveMenus::OpenSave(Write fn,bool campaign) {
    return fn && data->Open(true,campaign,std::move(fn));
}
bool LocalSaveMenus::OpenLoad(bool campaign,bool dlc) { return data->Open(false,campaign,{},dlc); }
bool LocalSaveMenus::ContinueCampaign() {
    if (Visible() || data->playback || !data->load.empty()) return false;
    data->error.clear();
    data->mode=LocalSaveSlots::Kind::Campaign;
    if (!data->slots.Scan(data->names,data->mode)) {
        data->error="Could not list local saves.";
        return false;
    }
    if (data->names.empty()) return false;
    // As in SaveLoadManager::Continue, pick the most recent campaign.
    auto file=data->slots.Selected(data->names.front(),data->mode);
    if (file.empty() || (data->campaignRead && !data->campaignRead(file))) {
        data->error="Could not read the latest campaign save.";
        return false;
    }
    data->load=std::move(file);
    return true;
}
void LocalSaveMenus::Close() {
    if (data->ReplaysVisible()) data->ShowReplays(false);
    else data->Hide();
}
bool LocalSaveMenus::Visible() const { return data->files.saves.Active() || data->ReplaysVisible(); }
ui::Scene* LocalSaveMenus::Current() const {
    return data->ReplaysVisible()?data->files.replays.Current():data->files.saves.Current();
}
UIDialog& LocalSaveMenus::Dialog() const { return data->files.Dialog(); }
ui::ListBox* LocalSaveMenus::List(const ui::Element& e) { return data->files.List(e); }
bool LocalSaveMenus::Dispatch(ui::Element& e,const MauiEvent& event) {
    return data->files.Dispatch(e,event);
}
const std::string& LocalSaveMenus::LastError() const { return data->error; }
const std::string& LocalSaveMenus::LastSaved() const { return data->saved; }
std::string LocalSaveMenus::TakeLoad() {
    auto result=std::exchange(data->load,{});
    bool prepared=bool(data->mode==Data::Kind::Campaign?data->campaignRead:data->read);
    if (!result.empty() && !prepared && LocalSaveSlots::Inspect(result)!=data->mode) {
        data->Fail("Save is no longer available.");
        result.clear();
    }
    return result;
}
} // namespace Moho
