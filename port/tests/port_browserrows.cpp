#include "GameBrowser.h"
#include "ScriptState.h"
#include "browserrows_fixture.h"

namespace browserrows {
using namespace Moho;
static lua_State* state;
struct Native {
    GameBrowserHost host;
    GameBrowser browser{host};
    ui::Scene scene;
    ui::Element status,online,bar,controls[13][7],arrows[4];
    std::array<float,4> bounds{};
    Native() {
        host.state=state;
        host.width=[](const std::string&,const char* text) { return Measure(text); };
        host.localize=Label;
        host.onlinePlayers=Online;
        host.scrollbarRange=[&](auto& element,const auto& value) {
            Check(&element==&bar);
            bounds=value;
        };
        browser.clock=[] { return 0; };
        browser.scene=&scene;
        browser.playersOnline=&online;
        browser.scrollbar=&bar;
        browser.selected=int(Selected());
        browser.tab=Tab();
        browser.scroll=Scroll();
        browser.sort=Column();
        browser.maps["known"]="display name";
        status.name="label_status";
        scene.AddLayer(status);
        for (U i=0;i<4;++i) browser.arrows[i]=arrows+i;
        for (U i=0;i<13;++i) {
            auto& row=browser.rows[i];
            auto* c=controls[i];
            row.button=c;
            row.lock=c+1;
            row.name=c+2;
            row.name->rect.x1=Width(i);
            row.map=c+3;
            row.players=c+4;
            row.gameType=c+5;
            row.ping=c+6;
            c->checked=true;
            for (U j=1;j<7;++j) c->AddChild(c+j);
        }
    }
    void Add(bool friends,U i) {
        GSMGameData game;
        game.mUnknown38=(std::uint64_t(7)<<32)+i;
        game.mUnknown84=Title(i);
        game.mUnknown48=Map(i);
        game.mVictory=Victory(i);
        game.mUnknown25=Players(i);
        game.mUnknown17C=Locked(i);
        game.mUnknown19C=Hidden(i);
        browser.Receive(friends,game);
    }
    void Show() {
        browser.Refresh();
        Header(browser.selected,browser.maximum,browser.friendMaximum,online.visible,online.style.text,
               status.style.text,bounds.data());
        for (U i=0;i<13;++i) {
            auto& row=browser.rows[i];
            auto* c=controls[i];
            U mask=0;
            for (U j=0;j<7;++j) if (c[j].visible) mask|=1u<<j;
            Row(U(row.id),U(row.id>>32),row.index,mask,c->checked,c[2].style.text,c[3].style.text,
                c[4].style.text,c[5].style.text);
        }
    }
};
static void OversizedFriendList() {
    Native probe;
    probe.browser.tab=1;
    for (U i=0;i<29;++i) probe.Add(true,i);
    probe.browser.Refresh();
    Check(probe.browser.friendMaximum==29);
    for (int i=0;i<13;++i)
        Check(probe.browser.rows[i].button->visible && probe.browser.rows[i].index==i);
}
} // namespace browserrows
int main(int argc,char** argv) {
    Moho::ScriptState vm;
    browserrows::state=vm.Get();
    browserrows::Check(vm.Run(browserrows::lua,"@browser")==0);
    browserrows::OversizedFriendList();
    return browserrows::Run<browserrows::Native>(argc,argv);
}