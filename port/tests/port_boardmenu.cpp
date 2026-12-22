#include "boardmenu_fixture.h"
#include "asyncnetwork_native.h"
#include "LeaderboardMenu.h"
#include "LiveMenu.h"
#include "MauiEvent.h"

namespace boardmenu {
using namespace Moho;
struct Native {
    asyncnetwork::Queue queue;
    LeaderboardMenuHost host;
    LiveMenuHost liveHost;
    LiveMenu live{liveHost};
    ui::Scene board,previous;
    ui::Element items[Count];
    bool nav=true;
    LeaderboardMenu state;
    LeaderboardMenuHost& Configure() {
        host.worker=queue.Services();
        host.live=&live;
        host.controller=liveHost.controller=trial.Controller();
        host.navigation=liveHost.navigation=&nav;
        host.load=[&](const char* alias,const char* name) { mainmenu::Load(alias,name);return &board; };
        host.remove=mainmenu::Remove;
        host.bind=[](const char* name,LeaderboardAction id) { mainmenu::Add(name,U(id)); };
        host.unbind=mainmenu::Drop;
        host.transitions.hide=[](ui::Scene&) { mainmenu::Transition(false); };
        liveHost.transitions.show=[](ui::Scene&) { mainmenu::Transition(true); };
        host.frameUpdates=[](bool start) { Frame(false,start); };
        liveHost.frameUpdates=[](bool start) { Frame(true,start); };
        liveHost.focus=[&](ui::Element* target) {
            Check(target==&items[Wheel]);mainmenu::Service("focus",true);
        };
        host.localize=Lookup;
        host.selectSound=host.backSound=Sound;
        return host;
    }
    Native() : state(Configure()) {
        board.visible=trial.i&1;
        board.active=trial.i&2;
        previous.visible=false;
        previous.active=true;
        for (int j=0;j<Count;++j) {
            items[j].name=names[j];
            if (j>=Start) items[j].style.text="marker";
            if (trial.Has(j)) (j==Wheel?previous:board).AddLayer(items[j]);
        }
        live.menu=&previous;
    }
    void Init() { state.Initialize(); }
    void Rows() {
        for (int r=0;r<36;++r) {
            const auto& row=state.rows[r/12][r%12];
            ui::Element* data[]={row.group,row.rank,row.player,row.games,row.wins,
                                 row.score,row.skill,row.high,row.average,row.background};
            for (int c=0;c<10;++c) {
                int index=slots[r][c];
                auto* expected=index && trial.Has(index)?&items[index]:nullptr;
                Check(data[c]==expected);
                if (expected && c>0 && c<9) Check(expected->style.text.empty());
            }
        }
    }
    void Show() {
        U flags=state.active|state.busy<<1|state.pending<<2|state.leftHeld<<3|state.rightHeld<<4|
                state.initialized<<5|board.visible<<6|previous.visible<<7|nav<<8|live.active<<9;
        U buttons=0;
        for (int i=0;i<3;++i) buttons|=items[FirstButton+i].checked<<i;
        State(state.first,state.selected,state.page,state.total,state.category,
              state.options[0],state.options[1],state.options[2],state.filter,
              flags,buttons,items[Title].style.text);
    }
    void PrepareScroll() {
        state.first=trial.First();state.selected=trial.Selected();state.total=trial.Max();state.page=4;
    }
    void Analog(int axis,int y,int trigger) {
        MauiEvent e;
        e.axis=EMauiJoystickAxis(axis);e.joystickY=std::int16_t(y);e.trigger=std::uint8_t(trigger);
        Check(state.Dispatch(LeaderboardAction::Analog,e));
    }
    void Button(int type,int button) {
        MauiEvent e;e.type=EMauiEventType(type);e.button=EMauiJoystickButton(button);
        Check(state.Dispatch(LeaderboardAction::Button,e));
    }
    void Scroll(bool up) { if (up) state.Up();else state.Down(); }
    void Select(int category,bool refresh) { state.Select(category,refresh); }
    void SetOption(int type,int option,bool refresh) { state.SetOption(type,option,refresh); }
    void Step(int direction) { state.Step(direction); }
    void Refresh() { state.Refresh(); }
    void Filter() { state.ToggleFilter(); }
    void Update() { state.Update(); }
    void Pump() { queue.Pump(); }
    void Close() { state.Close(); }
    void Stop() { state.Shutdown();Check(!state.initialized && !state.scene); }
};
} // namespace boardmenu
int main(int argc,char** argv) { return boardmenu::Run<boardmenu::Native>(argc,argv); }