#include "WldSessionUI.h"
#include "SessionLaunch.h"
#include "WldUIProvider.h"

namespace Moho {

bool WldSessionUI::LoadMaui() {
    auto* ui=Current();
    if (!loadingMaui) {
        if (ui) ui->PrefetchTextures();
        loadingMaui=true;
        return false;
    }
    if (!ui || !ui->TexturesReady()) return false;
    loadingMaui=false;
    if (auto* active=Current()) active->CreateGameInterface(queue.Pending()->mReplay);
    phase.phase=6;
    return true;
}

bool WldSessionUI::LoadScenes() {
    if (!loadingScenes) {
        if (auto* ui=Current()) ui->CreateNewUI();
        textures.Preload(resources);
        loadingScenes=true;
        return false;
    }
    if (!textures.Ready()) return false;
    loadingScenes=false;
    if (auto* ui=Current()) ui->PostNewUIInit();
    phase.phase=7;
    return true;
}

bool WldSessionUI::Prepare(IClientManager& clients) {
    queue.Take().reset();
    if (attach) attach();
    clients.Ready();
    phase.phase=9;
    if (sampleMemory) sampleMemory();                                          // 0xbbca20
    return false;
}

void WldSessionUI::Start() {
    if (release) release();
    phase.phase=11;
    if (auto* ui=Current()) ui->OnStart();
}

bool WldSessionUI::Ready(IClientManager& clients) {
    if (poll) poll();
    if (clients.EveryoneReady()) {
        Start();
        return true;
    }
    if (auto* ui=Current()) ui->StartWaitingDialog();
    phase.phase=10;
    return false;
}

void WldSessionUI::UpdateTimeouts(IClientManager* clients) {
    bool timeout=clients && clients->CheckTimeouts();
    if (timeout) {
        if (showTimeout) showTimeout();
    } else if (timedOut && hideTimeout) {
        hideTimeout();
    }
    timedOut=timeout;
}

bool WldSessionUI::ExitRequested() {
    if (!phase.pendingExit) return false;
    phase.pendingExit=false;
    phase.phase=13;
    return true;
}

bool WldSessionUI::Waiting(IClientManager& clients) {
    if (ExitRequested()) return false;
    if (poll) poll();
    if (clients.EveryoneReady()) {
        if (auto* ui=Current()) ui->StopWaitingDialog();
        Start();
        return true;
    }
    UpdateTimeouts(&clients);
    return false;
}

bool WldSessionUI::Advance(IClientManager& clients) {
    switch (phase.phase) {
    case 5: return LoadMaui();
    case 6: return LoadScenes();
    case 7: return Prepare(clients);
    case 9: return Ready(clients);
    case 10: return Waiting(clients);
    default: return false;
    }
}

} // namespace Moho
