#include "Scoreboard.h"
#include "Client.h"
#include "ClientManager.h"
#include "GameSessionManager.h"
#include "SCGameSessionServices.h"
#include "SessionLaunch.h"
#include "SimDriver.h"
#include "UIMap.h"
#include "UserFrameServices.h"
#include "UserResearch.h"
#include "UserWorldInput.h"

namespace Moho::ui {
namespace {
ScoreboardRow* FindRow(std::array<ScoreboardRow,8>& rows,int army) {
    for (auto& row:rows) if (row.army==army) return &row;
    return nullptr;
}

bool ReadStats(const ScoreboardHost& host,unsigned id,float& ping,int& speed) {
    if (host.connectionStats) return host.connectionStats(id,ping,speed);
    if (!host.session || !host.session->driver) return false;
    auto* client=host.session->driver->Clients().FindClient(id);
    if (!client || !client->Active()) return false;
    ping=client->Latency();
    speed=client->SpeedLimit();
    return true;
}
}

void Scoreboard::Listen(bool enabled) {
    listener.reset();
    if (!host.speaking) return;
    if (!enabled) { host.speaking({}); return; }
    listener=std::make_shared<int>(0);
    host.speaking([this,alive=std::weak_ptr<int>(listener)](unsigned id) {
        if (!alive.expired()) Speaking(id);
    });
}

void Scoreboard::Speaking(unsigned id) {                                       // 0xc09b60
    auto* manager=Current();
    if (!manager) return;
    GSMGameData game;
    manager->ReadGame(game);
    if (auto* player=GameSessionManager::FindPlayer(game,id)) {
        MapSlot<8>(timers,player->mUnknown14)=0;
        Voice(*player,true);
    }
}

void Scoreboard::Voice(const GSMPlayerData& player,bool talking) {             // 0xc09c80, 0xc099e1
    if (talking && !Multiplayer()) return;
    auto* row=FindRow(rows,player.mUnknown14);
    auto* record=Player(player.mUnknown14);
    if (!row || !row->mic || !record) return;
    unsigned id=player.mUnknown10;
    bool available=host.hasVoice && host.hasVoice(id) && player.mUnknown2A;
    row->mic->SetVisible(available);
    if (available) {
        constexpr auto on="/textures/ui/common/pc/frontend/common/mic_on.dds";
        constexpr auto off="/textures/ui/common/pc/frontend/common/mic_off.dds";
        constexpr auto mute="/textures/ui/common/pc/frontend/common/mic_mute.dds";
        Buttons(*row->mic,talking?on:off,mute,mute,off);
    }
    record->mic=available;
    // The immediate notification remembers mute without showing its icon.
    // The timed refresh updates that icon only for a voice-capable player.
    if (talking || (available && row->micMuted)) {
        record->muted=!host.muted || host.muted(id);
        if (!talking) row->micMuted->SetVisible(record->muted);
    }
}

bool Scoreboard::CanChallenge() const {
    auto* frames=Frames();
    return frames && frames->betsEnabled && !(host.selection && host.selection->allowFocusChange);
}

void Scoreboard::Update(float dt) {
    if (!scene || !active) return;
    UpdateConnections(dt);
    if (!CanChallenge()) {
        if (challenge) challenge->SetVisible(false);
        return;
    }
    auto* frames=Frames();
    const auto& request=frames->request;
    if (challenge) challenge->SetVisible(true);
    auto* key=request.rounds==1?"label_issue_challenge":"label_raise_stakes";
    if (challengeLabel) Label(challengeLabel,host.text?host.text("pc_matchmaking_messages",key):key);
    unsigned local=frames->start?frames->start->localIndex:255;
    bool enabled=(request.source==local || request.source==255) && request.rounds<5 && request.state==0;
    if (challengeBack) challengeBack->SetVisible(enabled);
    if (challengeFrame) challengeFrame->SetVisible(enabled);
    Label(multiplier,std::to_string(request.rounds)+"x");
}

void Scoreboard::UpdateConnections(float dt) {                                 // 0xc095e0
    elapsed+=dt;
    if (Campaign() || pad) return;
    auto* current=Current();
    if (!current) return;
    GSMGameData game;
    current->ReadGame(game);
    if (!(elapsed>.5f)) return;
    for (const auto& entry:game.mPlayers) {
        const auto& player=entry.second;
        int index=player.mUnknown14;
        if (index<0 || player.mUnknown2B) continue;
        auto* row=FindRow(rows,index);
        auto* armies=Armies();
        if (row && row->faction && armies) {
            for (auto* army:armies->armies) {
                if (!army || int(army->mConstant.mIndex)!=index) continue;
                auto* record=Player(index);
                if (army->mVariable.mUnknown160 && record) {
                    record->faction="/textures/ui/common/pc/frontend/common/mic_muted.dds";
                    Image(row->faction,record->faction.c_str());
                }
                break;
            }
        }
        if (row && row->ping && row->sim) {
            float latency=0;
            int speed=0;
            if (player.mUnknown2A && ReadStats(host,player.mUnknown10,latency,speed)) {
                Label(row->ping,std::to_string(int(latency)));
                Label(row->sim,std::to_string(speed));
            } else {
                Label(row->ping," ");
                Label(row->sim," ");
            }
        }
        auto& interval=MapSlot<8>(timers,index);
        if (interval>2.f) {
            interval=0;
            Voice(player,false);
        } else interval+=elapsed;
    }
    elapsed=0;
}
} // namespace Moho::ui
