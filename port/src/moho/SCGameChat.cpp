#include "SCGameSessionManager.h"
#include "SCGameSessionServices.h"
#include "GSMConnection.h"
#include "SimDriver.h"
#include "UISceneChat.h"
#include "UISceneEdit.h"

namespace Moho {
void SCGameSessionManager::AppendSummary(const std::string& line) const {
    auto services=mHost.services;
    if (!services) return;
    if (services->summaryLine) services->summaryLine(line);
    else ui::AppendChatLine(services->summary,line,services->scrollBottom);
}

void SCGameSessionManager::SubmitSummaryChat() {
    auto services=mHost.services;
    auto* scene=services?services->summary:nullptr;
    auto* input=scene?scene->Find("editbox_chat"):nullptr;
    if (!input || input->style.text.empty()) return;
    auto link=mTransport?mTransport->connection:nullptr;
    if (!link || !link->IsCurrent(this)) return;
    auto message=input->style.text;
    auto line=ui::ChatLine(LocalPlayer().mUnknown40,message);
    auto* text=message[0]?message.c_str():nullptr;
    if (services->sendChat) services->sendChat(1,text);
    else SendChat(1,text,[services]() -> IClientManager* {
        return services->driver?&services->driver->Clients():nullptr;
    });
    AppendSummary(line);
    ui::EditBox(*input).SetText({});
}

void SCGameSessionManager::SummaryPayload(unsigned id,const std::string& text) const {
    auto services=mHost.services;
    if (!services || (!services->summary && !services->summaryLine)) return;
    GSMGameData game;
    ReadGame(game);
    auto* player=FindPlayer(game,id);
    if (player && !player->mUnknown40.empty()) AppendSummary(ui::ChatLine(player->mUnknown40,text));
    else AppendSummary({});
}

void SCGameSessionManager::GamePayload(const std::string& text) const {
    auto services=mHost.services;
    if (!services || !services->chatLog) return;
    auto& log=*services->chatLog;
    // The in-game log keeps the newest message first. The summary's
    // label instead appends messages and scrolls to the bottom.
    if (log.empty()) log=text;
    else log=text+'\n'+log;
}

void SCGameSessionManager::Payload(unsigned id,const gpg::MemBuffer<const char>& data) {
    std::string text;
    if (data.mBegin && data.mEnd && data.mEnd>data.mBegin)
        text.assign(data.mBegin,data.mEnd);
    if (!mClosedOnce) GamePayload(text);
    else if (mHost.services && mHost.services->summaryVisible) SummaryPayload(id,text);
}
} // namespace Moho
