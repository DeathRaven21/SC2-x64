#include "mpactions_fixture.h"
#include "../src/moho/MultiplayerSummary.h"
#include "../src/moho/GSMGameData.h"
#include "../src/moho/SCGameSessionServices.h"

namespace mpactions {
using namespace Moho;
struct Native {
    MultiplayerSummaryHost host;
    SCGameSessionServices services;
    MultiplayerSummary menu{host};
    ui::Scene scene;
    ui::Element group,players,tab[4],row[4],mark[4],prompt,source;
    SummaryPlayer data[8];
    bool navigation=false;
    Native() {
        group.name="rg_navbtns";
        group.kind=ui::Kind::RadioGroup;
        scene.AddLayer(group);
        prompt.name=names[Prompt];
        prompt.visible=false;
        scene.AddLayer(prompt);
        for (U j=0;j<4;++j) {
            tab[j].name=names[j];
            tab[j].kind=ui::Kind::Toggle;
            tab[j].selectionIndex=int(j);
            tab[j].checked=Toggle(j);
            tab[j].SetParent(&group);
            scene.AddLayer(tab[j]);
            row[j].name=names[Player1+j];
            row[j].kind=ui::Kind::Frame;
            row[j].rect={0,int(j*25),100,int(j*25+20)};
            row[j].selectionIndex=int(j+1);
            row[j].SetParent(&players);
            scene.AddLayer(row[j]);
            mark[j].name=names[Selected1+j];
            mark[j].visible=Mark(j);
            scene.AddLayer(mark[j]);
            menu.profiles[j]=Present(j);
        }
        host.controller=true;
        host.hasSession=HasWorld();
        host.pauseBlocked=Paused();
        host.services=&services;
        host.navigation=&navigation;
        host.load=[this](const char*,const char*) { return &scene; };
        host.activate=Activate;
        host.requestExit=Request;
        host.replayMenu=Replay;
        host.pause=Pause;
        host.submitChat=Chat;
        host.showCategory=Draw;
        host.showStatistic=Page;
        host.profile=Show;
        host.readGame=[](GSMGameData& game) {
            Read();
            for (int j=0;j<8;++j) {
                U slot=Slot(j);
                if (!Found(slot)) continue;
                GSMPlayerData player;
                player.mId=static_cast<std::int64_t>(Id(slot));
                player.mUnknown10=slot;
                player.mUnknown2A=Remote(slot);
                game.mPlayers.emplace(static_cast<unsigned char>(j/2),player);
            }
        };
        menu.Initialize();
        services.summaryVisible=Open();
        menu.current=i%4;
        for (int j=0;j<8;++j) data[j].slot=Slot(j);
        for (int j=0;j<3;++j)
            for (U k=0;k<CountFor(j);++k) data[0].detail[j].emplace(std::to_string(k),float(k));
        for (int j=0;j<Rows();++j) {
            menu.winners.push_back(&data[j]);
            menu.losers.push_back(&data[4+j]);
            menu.players.push_back(&data[j]);
        }
    }
    void Send(const Input& e) {
        MauiEvent event;
        event.type=EMauiEventType(e.type);
        event.keyCode=int(e.key);
        event.button=EMauiJoystickButton(e.button);
        event.axis=EMauiJoystickAxis(e.axis);
        event.joystickX=std::int16_t(e.x);
        event.joystickY=std::int16_t(e.y);
        event.sampleX=std::int16_t(e.sampleX);
        event.sampleY=std::int16_t(e.sampleY);
        source.selectionIndex=e.source;
        auto& from=e.action==3?tab[e.source]:source;
        Check(menu.Dispatch(SummaryAction(e.action),&from,event));
    }
    void CheckShortSide() {
        menu.winners.clear();
        host.readGame=[](GSMGameData&) { Check(false); };
        Send({7,7,1});
    }
    void Dump() {
        U flags=prompt.visible;
        for (int j=0;j<4;++j) flags|=(U(tab[j].checked)<<j | U(mark[j].visible)<<(j+4))<<1;
        Status(menu.tab,menu.category,menu.statCount,menu.stat,menu.current,navigation,flags,group.radioSelection);
    }
};
} // namespace mpactions
int main(int argc,char** argv) {
    mpactions::Native().CheckShortSide();
    return mpactions::Run<mpactions::Native>(argc,argv);
}
