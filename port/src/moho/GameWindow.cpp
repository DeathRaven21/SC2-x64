#include "GameWindow.h"
#include "MainMenu.h"
#include "MauiEvent.h"
#include "UserPrefs.h"
#include "gpg/Str.h"

namespace Moho {
WSupComFrame::WSupComFrame(GameWindowHost& h,const char* title,WindowPoint position,
                           WindowSize size,std::int32_t style):host(h) {
    auto caption=gpg::STR_Utf8ToWide(title);
    if (host.create) handle=host.create(caption.c_str(),position,size,style,L"frame");
    if (host.minimumSize) host.minimumSize(host.minimum);
    if (host.icon) host.icon(L"IDI_WIN_FAICON",4);
}

WSupComFrame::~WSupComFrame() {
    if (host.destroy) host.destroy();
}

void WSupComFrame::Maximize(bool value) {
    if (host.maximize) host.maximize(value);
    maximized=value;
}

void WSupComFrame::OnClose() {
    if (host.minimized && host.minimized()) {
        if (host.exitLoop) host.exitLoop();
        return;
    }
    if ((host.loading && host.loading()) || (host.blocked && host.blocked()) ||
        (host.moviePlaying && host.moviePlaying())) return;
    if (host.menu) host.menu->Dispatch(MainMenuAction::Exit,MauiEvent{},nullptr,{});
}

void WSupComFrame::OnMove() {
    if (host.configuring || (host.minimized && host.minimized())) return;
    if (!host.prefs || !host.position) return;
    // The frame can have moved again between the two independent queries.
    host.prefs->WriteInt("Windows.Main.x",host.position().x);
    host.prefs->WriteInt("Windows.Main.y",host.position().y);
}

const std::array<WSupComFrame::Binding,2>& WSupComFrame::Events() {
    static constexpr std::array<Binding,2> table{{
        {Event::Close,&WSupComFrame::OnClose},
        {Event::Move,&WSupComFrame::OnMove}
    }};
    return table;
}

void WSupComFrame::Dispatch(Event event) {
    for (auto& binding:Events()) if (binding.event==event) (this->*binding.handler)();
}
} // namespace Moho
