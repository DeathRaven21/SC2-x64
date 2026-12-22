#include "Scoreboard.h"
#include "SCGameSessionServices.h"
#include "SimDriver.h"
#include "UISceneButton.h"
#include "UISceneTextures.h"
#include "UserFrameServices.h"
#include "UserResearch.h"
#include <cstdlib>

namespace Moho::ui {
void Scoreboard::Buttons(Element& item,const char* normal,const char* down,const char* over,
                         const char* disabled) const {
    SetButtonTextures(item,normal,down,over,disabled,[this](const char* path) {
        if (host.textures) host.textures->Queue(path);
    },[this](Element& e) {
        SceneButton button;
        button.device=host.device;
        button.textures=host.textures;
        button.Refresh(e);
    });
}

void Scoreboard::Highlight(int index,bool selected) {
    if (unsigned(index)>=rows.size()) return;
    auto* item=rows[index].background;
    if (!item) return;
    constexpr auto normal="/textures/ui/common/360/hd/skirmish/playerbg_u.dds";
    constexpr auto active="/textures/ui/common/360/hd/skirmish/playerbg_o.dds";
    constexpr auto hover="/textures/ui/common/360/hd/skirmish/playerbg_w.dds";
    constexpr auto disabled="/textures/ui/common/360/hd/skirmish/playerbg_d.dds";
    Buttons(*item,selected?active:normal,active,hover,disabled);
}

void Scoreboard::Navigate(bool up) {
    if (!pad) return;
    int was=selected;
    if (up) {
        if (selected>0) --selected;
    } else if (unsigned(selected+1)<order.size()) {
        auto* group=rows[selected+1].group;
        if (group && group->visible) ++selected;
    }
    Card(0);
    Highlight(was,false);
    Highlight(selected,true);
}

void Scoreboard::Mute(Element& item) {                                        // 0xc09c20
    ScoreboardPlayer* player=nullptr;
    for (const auto& row:rows) if (row.group && row.group==item.parent) {
        player=row.player;
        break;
    }
    if (!player || player->army==FocusArmy()) return;
    if (player->mic) player->muted=!player->muted;
    if (unsigned(item.selectionIndex)<rows.size())
        if (auto* icon=rows[item.selectionIndex].micMuted)
            icon->SetVisible(player->mic && player->muted);
    if (host.setMuted) host.setMuted(unsigned(player->player),player->muted);
}

void Scoreboard::RequestBet() {
    auto* world=Frames();
    auto* armies=Armies();
    int index=FocusArmy();
    if (!world || index<0 || !armies || !armies->Army(unsigned(index)) || world->request.rounds>=5) return;
    if (host.requestBet) host.requestBet();
    else if (host.session && host.session->driver) host.session->driver->RequestBet();
}

bool Scoreboard::Dispatch(unsigned i,Element& item,const MauiEvent& event) {
    switch (i) {
    case 0: if (event.keyCode==1) Mute(item);break;
    case 1: if (event.keyCode==1) Close();break;
    case 2: if (event.keyCode==1) RequestBet();break;
    case 3:
        if (event.button==EMJB_Back || event.button==EMJB_B) Toggle();
        else if (event.button==EMJB_Start && host.start) host.start();
        return false;
    case 4:
        if (event.type==MET_JoystickAnalogMotion && event.axis==EMJA_LeftThumbstick &&
            std::abs(int(event.joystickY))>0x1ea9 && std::abs(int(event.joystickX))<0x1ea9)
            Navigate(event.joystickY>0);
        break;
    }
    return true;
}
} // namespace Moho::ui
