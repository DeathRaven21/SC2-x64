#pragma once
#include "stock_frontend_native.h"
#include "stock_play_record.h"
#include "../src/moho/FrontendFileMenus.h"
#include "../src/moho/LocalSaveSlots.h"
#include "../src/moho/GamePauseMenu.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/UIKeyMap.h"
#include "../src/moho/MultiplayerResultsMenu.h"
#include "../src/moho/SCGameSessionServices.h"
#include "../src/moho/UIFileValidation.h"
#include "../src/moho/UISceneDraw.h"
#include <utility>

namespace stockplay {
using namespace Moho;

// The frontend can disappear before its manager sees the last sim frame.
// Keep only its event flags and services, never a pointer to the title window.
struct SkirmishResultsLaunch {
    struct Dialog { UIDialog* target=nullptr; };
    // The manager outlives the lobby. Release its menu destination on
    // every exit, including cancellation or a failed launch.
    struct LobbyDialog {
        std::shared_ptr<Dialog> route;
        LobbyDialog(const std::shared_ptr<Dialog>& link,UIDialog& menu):route(link) {
            route->target=&menu;
        }
        LobbyDialog(const LobbyDialog&)=delete;
        LobbyDialog& operator=(const LobbyDialog&)=delete;
        ~LobbyDialog() { route->target=nullptr; }
    };
    std::shared_ptr<SCGameSessionServices> services;
    std::shared_ptr<FrontendSummaryState> events;
    std::shared_ptr<Dialog> dialog;
    // The slot keeps the manager used by the prepared-launch listeners.
    std::shared_ptr<FrontendSession> loaded;
    void Prepare(FrontendSkirmish& frontend) {
        services=MultiplayerResultsMenu::Prepare(frontend);
        events=frontend.services.summary;
        dialog=std::make_shared<Dialog>();
        std::weak_ptr<Dialog> dest=dialog;
        // BeginCountdown and ShowLaunching use the lobby's modal dialog.
        // Later ShowSummary can present an OK in the active world.
        if (!frontend.sessionHost.dialog) frontend.sessionHost.dialog=[dest](const DialogRequest& request) {
            if (auto d=dest.lock();d && d->target) d->target->Show(request);
        };
        if (!frontend.sessionHost.dialogVisible) frontend.sessionHost.dialogVisible=[dest] {
            auto d=dest.lock();
            return d && d->target && d->target->IsOpen();
        };
        if (!frontend.sessionHost.toggleDialog) frontend.sessionHost.toggleDialog=[dest](bool visible) {
            if (auto d=dest.lock();d && d->target) d->target->SetVisible(visible);
        };
    }
};
} // namespace stockplay

#include "stock_play_files.h"

namespace stockplay {
// Keep the results picker in the preview directory. Use the active
// recorder for copies and the confirmed local file actions for changes.
class SkirmishResults final : private UserDirectories, private SpecialFileSearch {
    bool Documents(std::wstring&) const override { return false; }
    void Create(const std::wstring&) const override {}
    Handle First(const wchar_t*,Entry&) override { return invalid; }
    bool Next(Handle,Entry&) override { return false; }
    unsigned LastError() override { return 18; }
    void Close(Handle) override {}

    static SCGameSessionManager& Manager(SessionLaunch& pending,const SkirmishResultsLaunch& prepared) {
        auto* manager=dynamic_cast<SCGameSessionManager*>(pending.mManager.get());
        if (!manager || manager->IsCampaign() || pending.mReplay || !prepared.services ||
            !prepared.events || !prepared.dialog || !pending.mInfo || !pending.mInfo->AsNew())
            throw std::runtime_error("Missing skirmish results launch");
        return *manager;
    }

    stockworld::Session& s;
    stockfrontend::Context& ctx;
    GameSessionManager& manager;
    SkirmishResultsLaunch launch;
    MatchRecording* recording;
    SessionExit exit{s.phase};
    SpecialDirectories paths{*this,{}};
    SpecialFileServices storage{paths,*this};
    FrontendFileMenus files{ctx.ui,ctx.L,ctx.launches,storage};
    MultiplayerResultsMenu results{ctx.ui,ctx.L,manager,*launch.services,launch.events};
    std::function<void()> previousEnd;
    ui::GamePauseHost* pause=nullptr;
    std::function<GameSessionManager*()> oldCurrent;
    std::function<void()> oldStop,oldQuit,oldEject,oldSummary;
    bool oldArmy=false,active=true,ready=false;
    ui::Element *hover=nullptr,*pressed=nullptr;
    unsigned modifiers=0;
    std::string saved;
    LocalReplaySlots replays;
    std::vector<std::string> rows;
    ui::ScenePainter* painter=nullptr;

    bool CanSave() const { return recording && recording->Beats()!=0; }
    bool Saving() const {
        auto* scene=files.replays.Current();
        return scene && scene->visible;
    }
    void Dialog(const std::string& text) {
        auto ok=LOC(ctx.L,"<LOC _Ok>OK");
        DialogRequest request;
        request.text=text.c_str();
        request.labels[0]=ok.c_str();
        files.Dialog().Show(request);
    }
    void Save(const std::string& stem) {
        if (!Saving() || files.Dialog().IsOpen() || !CanSave()) return;
        auto warning=FilenameValidationMessage(ctx.L,stem);
        if (!warning.empty()) return Dialog(LOC(ctx.L,warning.c_str()));
        auto name=stem+recording->Extension();
        if (!ValidReplayName(name)) return Dialog("Choose a valid local replay name.");
        if (auto target=replays.Editable(name)) {
            files.save.Confirm(true,[this,target,name] {
                if (!Saving() || !CanSave()) return;
                std::string message;
                auto writer=[this](const std::string& path,std::string& error) {
                    if (recording->SaveCopy(path.c_str())) return true;
                    error=recording->LastError();
                    return false;
                };
                if (!replays.Replace(target,writer,message))
                    return Dialog(message.empty()?"Could not replace the recording.":message);
                saved=name;
                files.replays.Activate(false);
            });
        } else {
            if (!recording->SaveCopy(name.c_str())) return Dialog(recording->LastError());
            saved=std::move(name);
            files.replays.Activate(false);
        }
    }
    void Erase() {
        auto index=unsigned(files.replays.list.Selected());
        if (!Saving() || files.Dialog().IsOpen() || index>=rows.size()) return;
        auto target=replays.Editable(rows[index]);
        if (!target) return Dialog("This recording cannot be removed.");
        files.save.Confirm(false,[this,target,name=rows[index]] {
            if (!Saving()) return;
            if (!replays.Recycle(target)) return Dialog("Could not move the recording to the Recycle Bin.");
            if (!_stricmp(saved.c_str(),name.c_str())) saved.clear();
            Rows(files.replays.list);
        });
    }
    void Rows(ui::ListBox& list) {
        list.Clear();
        std::vector<std::string> names;
        rows.clear();
        if (!replays.Scan(names)) return Dialog("Could not list local replays.");
        for (const auto& name:names) {
            auto dot=name.rfind('.');
            if (recording && dot!=std::string::npos && !_stricmp(name.c_str()+dot,recording->Extension())) {
                rows.push_back(name);
                list.Append(name.substr(0,dot).c_str());
            }
        }
        if (auto* panel=files.replays.Current()) {
            if (auto* b=panel->Find("b_02")) b->enabled=!rows.empty();
        }
        if (painter && !painter->PrepareList(list)) throw std::runtime_error(painter->Error());
    }
    void Initialize() {
        if (ready) return;
        files.BindResults(results);
        launch.dialog->target=&files.Dialog();
        ready=true;
    }
    void Show() {
        Initialize();
        if (auto* current=dynamic_cast<SCGameSessionManager*>(&manager)) current->ShowSummary();
        else {
            SCGameSessionHost host;
            host.services=launch.services;
            host.dialog=[this](const DialogRequest& r) { files.Dialog().Show(r); };
            std::weak_ptr<SCGameSessionServices> weak=host.services;
            ShowSessionSummary(host,[weak] {
                if (auto h=weak.lock();h && h->sessionExit) h->sessionExit->Request(7,false);
            });
        }
        if (auto* panel=results.menu.Current();panel && !CanSave()) {
            if (auto* b=panel->Find("btn_savereplay")) b->enabled=false;
            if (auto* t=panel->Find("label_savereplay")) t->style.color=0xff858585;
        }
    }
    void Send(ui::Element* item,const MauiEvent& event) {
        if (!item) return;
        auto* before=Current();
        files.Dispatch(*item,event);
        if (before!=Current()) Reset();
    }
    void Reset() {
        if (pressed) pressed->buttonPressed=false;
        hover=pressed=nullptr;
        ctx.ui.host.capture=nullptr;
    }
    void Click(const char* name) {
        auto* item=Find(name);
        if (!item || !item->enabled || !item->visible) return;
        MauiEvent event;
        event.keyCode=1;
        event.x=float(item->rect.x0+item->rect.x1)*.5f;
        event.y=float(item->rect.y0+item->rect.y1)*.5f;
        for (auto type:{MET_ButtonPress,MET_ButtonRelease}) {
            event.type=type;
            Send(item,event);
        }
    }
public:
    // Prepare the launch before opening the setup screen. Construct this
    // binding in a fresh offline skirmish after the simulation boots.
    SkirmishResults(stockworld::Session& session,stockfrontend::Context& context,
                    SessionLaunch& pending,const SkirmishResultsLaunch& prepared,MatchRecording* stream)
        :SkirmishResults(session,context,Manager(pending,prepared),prepared,stream) {}

    // A local v2 archive retains game settings and the manager's owner
    // index, never the original SessionLaunch or its recording stream.
    static std::unique_ptr<SkirmishResults> Restore(stockworld::Session& session,
             stockfrontend::Context& context,const stocksave::Session& slot) {
        auto owner=slot.SkirmishManager();
        if (slot.Campaign() || !owner || session.launch.replay) return {};
        if (slot.Loaded()) {
            auto* info=dynamic_cast<const LaunchInfoLoad*>(session.client.launch);
            if (!info || info->mOriginal.get()!=&slot.Original())
                throw std::runtime_error("Skirmish manager belongs to another save");
        } else if (owner!=session.launch.manager || dynamic_cast<SCGameSessionManager*>(owner.get())) {
            throw std::runtime_error("Expected the stored roster on restart");
        }
        // FrontendSaveBinding also selects StartPrepared for a stored
        // noncampaign manager. The local provider has no platform services.
        UIFrontEnd front;
        FrontendHostingServices hooks;
        FrontendHosting hosting(front,hooks);
        SessionPhase phase;
        SessionExit prepare(phase);
        if (!hosting.StartPrepared(prepare,owner) || front.sessions->Current()!=owner.get())
            throw std::runtime_error("Could not attach the saved skirmish manager");
        SkirmishResultsLaunch binding;
        binding.services=std::make_shared<SCGameSessionServices>();
        binding.events=hooks.summary;
        binding.dialog=std::make_shared<SkirmishResultsLaunch::Dialog>();
        binding.loaded=front.sessions;
        return std::unique_ptr<SkirmishResults>(new SkirmishResults(session,context,*owner,binding,nullptr));
    }
    const GameSessionManager& ActiveManager() const { return manager; }
private:
    SkirmishResults(stockworld::Session& session,stockfrontend::Context& context,GameSessionManager& game,
                    const SkirmishResultsLaunch& prepared,MatchRecording* stream)
        :s(session),ctx(context),manager(game),launch(prepared),recording(stream) {
        auto& hooks=*launch.services;
        *launch.events={};
        auto& host=files.replayHost;
        host.saveReplay=[this](const std::string& name) { Save(name); };
        host.refreshList=[this](ui::ListBox& list) { Rows(list); };
        host.loadReplay={};
        host.deleteReplay=[this](const std::string&) { Erase(); };
        results.host.showSummary=[this] { Show(); };
        hooks.localize=[this](const char* table,const char* key) { return ctx.ui.scripts.Text(key,table); };
        hooks.frames=&s.frameServices;
        hooks.world=&s.receiver;
        hooks.driver=&s.driver;
        hooks.sessionExit=&exit;
        previousEnd=std::exchange(s.frameServices.endManager,[this] {
            if (previousEnd) previousEnd();
            if (!launch.events->gameEnded) manager.NotifyGameEnded();
        });
    }
public:
    SkirmishResults(const SkirmishResults&)=delete;
    SkirmishResults& operator=(const SkirmishResults&)=delete;
    ~SkirmishResults() { Shutdown(); }

    // The HUD owner must outlive this binding. Campaign, replay and
    // standalone previews retain their existing pause callbacks.
    void BindPause(ui::GamePauseHost& host) {
        if (!active || pause) return;
        pause=&host;
        oldCurrent=std::exchange(host.current,[this] { return &manager; });
        oldStop=std::exchange(host.stopRecording,[this] { s.driver.StopRecording(); });
        oldQuit=std::exchange(host.quit,[this] { s.driver.QuitGame(); });
        oldEject=std::exchange(host.eject,[this] { s.driver.EjectOthers(); });
        oldSummary=std::exchange(host.summary,[this] { Show(); });
        oldArmy=std::exchange(host.hasArmy,s.db.mSource!=255);
    }

    void Update() {
        if (!active) return;
        s.DeliverStoppedFrame();
        results.Update();
    }
    bool Change(SessionChange& change) const {
        if (active && exit.Pending()) change={SessionChange::Kind::Lobby,{}};
        return bool(change);
    }
    bool Visible() const { return active && (results.menu.Visible() || files.Dialog().IsOpen()); }
    ui::Scene* Current() const {
        if (!Visible()) return nullptr;
        if (files.Dialog().IsOpen()) return files.Dialog().Current();
        return Saving()?files.replays.Current():results.menu.Current();
    }
    ui::Element* Find(const char* name) const {
        auto* panel=Current();
        return panel?panel->Find(name):nullptr;
    }
    const std::string& LastSaved() const { return saved; }
    const MultiplayerSummary& Summary() const { return results.menu; }
    // Same raw message fields as Window::Input. The headless runner
    // exercises these routes without a desktop window or graphics device.
    bool Input(UINT type,WPARAM key,LPARAM point) {
        if (!Visible()) return false;
        if (type==WM_CANCELMODE || type==WM_KILLFOCUS || type==WM_CAPTURECHANGED) {
            Reset();
            if (type!=WM_CAPTURECHANGED) modifiers=0;
            return true;
        }
        MauiEvent event;
        if (type==WM_KEYDOWN || type==WM_KEYUP || type==WM_CHAR) {
            if (type!=WM_CHAR) {
                unsigned mask=key==VK_SHIFT?1u:key==VK_CONTROL?2u:key==VK_MENU?4u:0u;
                if (type==WM_KEYDOWN) modifiers|=mask;
                else modifiers&=~mask;
                if (mask || type==WM_KEYUP) return true;
                // The PC summary (0xca5f60) leaves the keyboard map active.
                // Route its UI toggle through the normal focus and repeat checks
                // even after the simulation stops. Keep play commands blocked.
                if (!Saving() && !files.Dialog().IsOpen()) {
                    MauiKeyEvent chord{MET_Char,KeycodeMSWToMaui(int(key)),int(key),
                                       bool(modifiers&1),bool(modifiers&2),bool(modifiers&4)};
                    auto& keys=UIKeyMap::Get();
                    if (keys.MatchesAction(chord,"ren_ui")) keys.HandleKey(chord,unsigned(point));
                    return true;
                }
                if (key==VK_RETURN || key==VK_ESCAPE) {
                    if (!(point&(1<<30))) {
                        if (files.Dialog().IsOpen()) {
                            auto* no=Find("b_2_2");
                            if (no && no->visible) {
                                if (key==VK_ESCAPE) Click("b_2_2");
                            } else Click("b_1_1");
                        } else if (Saving()) Click(key==VK_RETURN?"b_01":"b_03");
                    }
                    return true;
                }
                if (key!=VK_LEFT && key!=VK_RIGHT && key!=VK_UP && key!=VK_DOWN &&
                    key!=VK_PRIOR && key!=VK_NEXT && key!=VK_HOME && key!=VK_END &&
                    key!=VK_INSERT && key!=VK_DELETE) return true;
                key=KeycodeMSWToMaui(int(key));
            } else if (key==VK_RETURN || key==VK_ESCAPE) return true;
            if (Saving() && !files.Dialog().IsOpen()) {
                event.type=MET_Char;
                event.keyCode=int(key);
                event.modifiers=modifiers&3u;
                auto* edit=ctx.ui.edits.Current();
                Send(edit?edit:Find("lb_manager"),event);
            }
            return true;
        }
        int x=short(LOWORD(point)),y=short(HIWORD(point));
        auto* hit=ctx.ui.host.capture;
        if (!hit && type!=WM_MOUSELEAVE) hit=Current()->Pick(x,y,false);
        event.x=float(x);
        event.y=float(y);
        if (type==WM_MOUSEWHEEL) {
            event.type=MET_WheelRotation;
            event.wheelRotation=GET_WHEEL_DELTA_WPARAM(key);
            event.wheelDelta=WHEEL_DELTA;
            Send(hover,event);
            return true;
        }
        if (hover!=hit) {
            event.type=MET_MouseExit;
            Send(hover,event);
            hover=hit;
            event.type=MET_MouseEnter;
            Send(hover,event);
        }
        if (type==WM_MOUSEMOVE) {
            event.type=MET_MouseMotion;
            Send(hit,event);
        } else if (type==WM_LBUTTONDOWN || type==WM_LBUTTONDBLCLK) {
            pressed=hit;
            event.keyCode=1;
            event.type=type==WM_LBUTTONDOWN?MET_ButtonPress:MET_ButtonDClick;
            Send(hit,event);
        } else if (type==WM_LBUTTONUP) {
            auto* target=ctx.ui.host.capture?ctx.ui.host.capture:pressed;
            pressed=nullptr;
            event.keyCode=1;
            event.type=MET_ButtonRelease;
            Send(target,event);
        }
        return true;
    }
    void BindPainter(ui::ScenePainter& draw) {
        results.host.painter=painter=&draw;
    }
    void Draw(PrimBatcher& batch,ui::ScenePainter& draw,float elapsed) {
        if (!Visible()) return;
        if (painter!=&draw) BindPainter(draw);
        ctx.ui.ticks.Update(elapsed,&ctx.ui.stack);
        files.Dialog().Update(elapsed);
        for (auto* scene:ctx.display.scenes) if (scene->visible && !draw.PrepareLayers(*scene,ctx.L))
            throw std::runtime_error(draw.Error());
        if (Saving() && !draw.PrepareList(files.replays.list)) throw std::runtime_error(draw.Error());
        ui::ScenePainter::State state{int(ctx.ui.host.width),int(ctx.ui.host.height),hover,pressed,{},{}};
        state.list=[this](const ui::Element& item) { return files.List(item); };
        if (!draw.Draw(batch,ctx.display,0,state)) throw std::runtime_error(draw.Error());
    }
    void Shutdown() {
        if (!active) return;
        active=false;
        s.frameServices.endManager=std::move(previousEnd);
        if (pause) {
            pause->current=std::move(oldCurrent);
            pause->stopRecording=std::move(oldStop);
            pause->quit=std::move(oldQuit);
            pause->eject=std::move(oldEject);
            pause->summary=std::move(oldSummary);
            pause->hasArmy=oldArmy;
            pause=nullptr;
        }
        if (ready) {
            Reset();
            if (Saving()) files.replays.Activate(false);
            launch.dialog->target=nullptr;
        }
        results.Shutdown();
        files.Shutdown();
        auto& hooks=*launch.services;
        hooks.frames=nullptr;
        hooks.world=nullptr;
        hooks.driver=nullptr;
        hooks.sessionExit=nullptr;
        hooks.localize={};
    }
};
} // namespace stockplay
