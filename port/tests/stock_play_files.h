#pragma once
#include "stock_save_session.h"
#include "../src/moho/SaveLoadPanel.h"

namespace stockplay {
// A session change must run after the event loop returns and its frame
// receiver and GPU resources have been released.
struct SessionChange {
    enum class Kind { None,Restart,Load,Lobby,Replay,Campaign };
    Kind kind=Kind::None;
    std::string file;
    int difficulty=2;
    bool skipNIS=false;
    explicit operator bool() const { return kind!=Kind::None; }
};

struct LocalFiles {
    using Dialog=ui::SaveLoadPanel;
    using Mode=Dialog::Mode;
    using Action=Dialog::Action;
    stocksave::Session* session=nullptr;
    SessionChange change;
    Dialog panel;
    bool ready=false,restarting=false,twice=false;
    std::string lastSaved;

    void Open(Mode mode,ui::ScenePainter& painter,stockworld::Session& s,int w,int h) {
        if (!session || change) return;
        if (!ready) {
            if (!panel.Initialize(painter,s.L,w,h)) throw std::runtime_error(panel.LastError());
            ready=true;
        }
        twice=false;
        if (!panel.Open(mode)) throw std::runtime_error(panel.LastError());
    }
    void Accept(Dialog::Result r,stockworld::Session& view) {
        if (!session || change || r.action==Action::None) return;
        if (r.action==Action::Save) {
            if (!session->Save(r.name.c_str(),view)) {
                panel.Error(session->LastError());
                return;
            }
            lastSaved=r.name;
            std::printf("Saved %s tick %d\n",lastSaved.c_str(),view.sim.mTick);
        } else if (r.action==Action::Load) {
            change={SessionChange::Kind::Load,std::move(r.name)};
        }
        twice=false;
        panel.Close();
    }
};
} // namespace stockplay
