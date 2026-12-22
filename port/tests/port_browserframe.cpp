#include "GameBrowser.h"
#include "FrontendPlayer.h"
#include "UIDialog.h"
#include "UISceneCheckbox.h"
#include "UISceneRadio.h"
#include "browserframe_fixture.h"

namespace browserframe {
using namespace Moho;
struct Native {
    GameBrowserHost host;
    GameBrowser data{host};
    ui::Scene scene;
    ui::Element items[Count];
    ui::SceneCheckbox checkbox;
    ui::SceneRadio radio;
    FrontendPlayer player;
    bool dlc=Bit(5),focused=false;
    ui::Element group;
    std::vector<SkirmishSetup::Map> maps;
    Native() {
        host.controller=Controller();
        host.gamerCard=[] { Send("card"); };
        host.mainMenu=[](bool visible) { Send("main",visible); };
        host.acquireEdit=[&](auto& edit) { Check(&edit==items+SearchBox);focused=true;Send("focus"); };
        host.editFocus=[&]() -> ui::Element* { return focused?items+SearchBox:nullptr; };
        host.player=&player;
        host.checkbox=&checkbox;
        host.radio=&radio;
        host.catalog=&maps;
        host.dlcEnabled=&dlc;
        for (U i=0;i<Maps();++i) {
            auto& map=maps.emplace_back();
            map.id=MapID(i);
            map.name=Name(i);
        }
        player.platform=Bit(6);
        player.userID=[] { return std::uint64_t(19); };
        player.displayName=[](std::uint64_t id) { Check(id==19);return "local user"; };
        host.hasAvatar=[](std::uint64_t id) { Check(id==19);Send("avatar");return Bit(7); };
        host.applyAvatar=[&](auto& e) { Check(&e==items+Avatar);Send("apply"); };
        host.localize=Localize;
        host.transitions.show=[](auto&) { Send("show"); };
        host.transitions.hide=[](auto&) { Send("hide"); };
        host.frameUpdates=[](bool value) { Send("frame",value); };
        host.activateMods=[] { Send("mods"); };
        host.loadSetup=[](bool single,bool dlc) { Check(!single);Send("load",dlc); };
        host.stopLan=[] { Send("lan"); };
        host.stopFind=[] { Send("stop"); };
        host.clearQuery=[] { Send("clear"); };
        host.addQuery=[](const auto& query) { Locate(query.c_str()); };
        host.beginFind=[&](GameBrowserData& browser,int kind,U filter,bool password,bool dlc) {
            Check(&browser==&data);Find(kind,filter,password,dlc);
        };
        host.releaseInput=[] { Send("release"); };
        host.closeDialog=[] { Send("close"); };
        host.skirmish=[](int mode,bool show) { Check(mode==1 && show);Send("skirmish"); };
        host.resetSession=[] { Send("reset"); };
        host.dialog=[](const auto& d) {
            Check(d.pause && !d.waiting && !d.tutorial && !d.labels[1] && !d.labels[2]);
            Prompt(d.text,d.labels[0]);
        };
        host.refreshRows=[] { Send("refresh"); };
        checkbox.dispatch=[&](auto& item,const MauiEvent& event) {
            Check(event.type==(item.checked?21:23));
            Send(&item==items+Region?"region":"password",item.checked);
            return false;
        };
        radio.texture=[&](auto& item,U) { Send(&item==items+Server?"server":"row",item.checked); };
        scene.visible=Bit(2);scene.active=Bit(3);
        for (U i=0;i<Count;++i) { items[i].name=names[i];scene.AddLayer(items[i]); }
        data.scene=&scene;
        data.initialized=true;
        data.filter=Filter();
        data.unknown274=Bit(4);
        data.tab=Tab();
        data.selected=int(Selected());
        data.status=1;
        data.reason=40;
        data.search=Query();
        data.clock=[] { return 0; };
        for (auto& row:data.rows) row.button=items+Row;
        data.maps.emplace("old","remove");
        data.Receive(false,GSMGameData{});
        data.Receive(true,GSMGameData{});
    }
    void Open() {
        data.Open(Mode(),true);
        if (!Controller()) {
            for (U i=0;i<Maps();++i) Check(data.maps.count(MapID(i)));
            if (player.platform && Mode()==2) TagName(items[Tag].style.text.c_str());
        }
    }
    void Close() { data.Activate(false); }
    void Search() { data.FindByName(); }
    void Update() {
        data.tab=Tab();
        data.selected=int(Selected());
        data.status=Status();
        data.reason=Reason();
        data.Receive(false,GSMGameData{});
        data.Receive(true,GSMGameData{});
        data.changed={Bit(10),Bit(11)};
        data.Update();
    }
    void StartInput() {
        data.scroll=7;
        data.passwordGroup=&group;
        items[SearchBox].style.text=SearchValue();
        items[Row].selectionIndex=SourceIndex();
        for (U i=0;i<13;++i) data.rows[i].index=Index(i);
    }
    void HideInput() { group.visible=false; }
    bool Action(U action,U key,const char* argument) {
        MauiEvent event;
        event.type=MET_Char;
        event.keyCode=key;
        auto* item=items+(action==16?Password:action==17?Region:action==20?SearchBox:Row);
        return data.Dispatch(GameBrowserAction(action),event,item,argument);
    }
    void List() {
        U ascending=0;
        for (U i=0;i<4;++i) if (data.ascending[i]) ascending|=1u<<i;
        ListState(data.scroll,data.tab,data.sort,data.previousSort,ascending,data.selected,
                  data.filter,data.unknown274,items[Mark].visible,items[Lock].visible,data.search);
    }
    void Show() {
        U flags=items[Mark].visible|(items[Lock].visible<<1)|(items[Region].checked<<2)|
                (items[Password].checked<<3);
        Frame(scene.visible,data.mode,data.tab,data.selected,data.changed[0]|data.changed[1]<<1,flags,
              data.status,data.reason,U(data.maps.size()),U(data.games[0].size()),U(data.games[1].size()));
        for (auto& entry:data.maps) std::printf(" <%s>",entry.second.c_str());
    }
};
} // namespace browserframe
int main(int argc,char** argv) { return browserframe::Run<browserframe::Native>(argc,argv); }