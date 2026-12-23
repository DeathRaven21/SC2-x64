#include "GameApplication.h"
#include "GameApplicationFrame.h"
#include "GameApplicationLifecycle.h"
#include "CallTracker.h"
#include "GameDisplay.h"
#include "GameSort.h"
#include "GameWindow.h"
#include "LocalGameDirectories.h"
#include "SavedGameFile.h"
#include "gpg/Time.h"

namespace Moho {
void FrameDurations::Push(float seconds) {
    auto next=Next(last);
    if (next==first) first=Next(first);
    samples[last]=seconds;
    last=next;
}

float FrameDurations::Median() const {
    std::array<float,10> scratch{};
    int count=0;
    for (unsigned i=first;i!=last;i=Next(i)) scratch[count++]=samples[i];
    GameSort(scratch.begin(),scratch.begin()+count,count);
    return scratch[count/2];
}

CScApp::CScApp(const CommandLine& command,ResourceManager& resources,DiskBootstrapServices disk,
               OpenLog openLog,GameApplicationHost& h)
    : IWinApp(command,resources,disk,openLog,"SupCom","SupremeCommander"),host(h),
      previousTicks(h.ticks?h.ticks():gpg::time::GetTicks()),
      product(SavedGamePreamble{}.mProduct) {
    GamePathNames::Get()=GamePathNames{};
}

CScApp::~CScApp()=default;

void CScApp::Frame() {
    if (host.frame) host.frame();
    else if (host.frames) host.frames->Update(*this,host);
}

bool CScApp::CreateInput() {
    return host.lifecycle && host.lifecycle->CreateInput();
}

void CScApp::Shutdown() {
    if (host.shutdown) host.shutdown();
    else if (host.lifecycle) host.lifecycle->Shutdown(*this,host.display);
}

bool CScApp::BlockSystemKeys() const {
    if (!host.display || !host.display->context) return false;
    const auto& heads=host.display->context().heads;
    return !heads.empty() && heads.front().fullscreen && mainWindow && mainWindow->active;
}
} // namespace Moho
