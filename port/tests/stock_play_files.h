#pragma once
#include "stock_play_load.h"
#include "../src/moho/LocalSaveView.h"
#include "../src/moho/UISceneScrollBar.h"

namespace stockplay {
// A session change must run after the event loop returns and its frame
// receiver and GPU resources have been released.
struct SessionChange {
    enum class Kind { None,Restart,Load,Lobby,Replay,Campaign };
    Kind kind=Kind::None;
    std::string file;
    int difficulty=2;
    bool skipNIS=false;
    std::unique_ptr<SavedGameLaunch> prepared{};
    explicit operator bool() const { return kind!=Kind::None; }
};

struct LocalFiles {
    stocksave::Session* session=nullptr;
    bool dlc=false;
    Moho::SteamMapPacks packs;
    SessionChange change;
    ui::LocalSaveView panel;
    unsigned modifiers=0;
    int wheel=0;
    std::string lastSaved;

    void Open(bool load,ui::ScenePainter& painter,ID3DDeviceResources& device,
              stockworld::Session& s,int w,int h) {
        if (!session || change) return;
        panel.Initialize(s.L,s.launches,device,painter,w,h);
        modifiers=0;
        wheel=0;
        LocalSaveMenus::Write save;
        if (!load) save=[this,&s](const std::string& file,std::string& error) {
            if (!session->Save(file.c_str(),s)) {
                error=session->LastError();
                return false;
            }
            std::printf("Saved %s tick %d\n",file.c_str(),s.sim.mTick);
            return true;
        };
        auto read=[this](const std::string& file) {
            change.prepared=session->Campaign()?stocksave::Session::ReadCampaign(file):
                                               SkirmishFileCheck::Read(file,dlc,packs);
            return bool(change.prepared);
        };
        if (!panel.Open(std::move(save),session->Campaign(),read,dlc)) throw std::runtime_error(panel.LastError());
    }
    void Collect() {
        auto file=panel.TakeLoad();
        if (!file.empty()) {
            change.kind=SessionChange::Kind::Load;
            change.file=std::move(file);
        }
        lastSaved=panel.LastSaved();
    }
    void Key(unsigned code,bool down,bool repeat) {
        if (code==VK_SHIFT || code==VK_CONTROL) {
            unsigned bit=code==VK_SHIFT?1u:2u;
            if (down) modifiers|=bit;
            else modifiers&=~bit;
            return;
        }
        if (!down) return;
        if (code==VK_ESCAPE || code==VK_RETURN) {
            if (!repeat) panel.Confirm(code==VK_RETURN);
        } else if (code==VK_LEFT || code==VK_RIGHT || code==VK_HOME || code==VK_END ||
                   code==VK_DELETE || code==VK_UP || code==VK_DOWN || code==VK_PRIOR ||
                   code==VK_NEXT || code==VK_INSERT) {
            panel.Character(KeycodeMSWToMaui(int(code)),modifiers);
        }
    }
};
} // namespace stockplay
