#include "WldSessionConsole.h"
#include "Localization.h"
#include "ReplayControls.h"
#include "SessionLaunch.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "UserWorldInput.h"
#include <cstdlib>

namespace Moho {
WldSessionConsole::WldSessionConsole(Console& console,SimConsoleContext& view)
    : mView(view),
      mIncrease(console,"WLD_IncreaseSimRate","Increase the game speed.",
                [this](const ConsoleArgs&) { Adjust(1); }),                    // 0x108d230
      mReset(console,"WLD_ResetSimRate","Increase the game speed.",
             [this](const ConsoleArgs&) { Adjust(0); }),                      // 0x108d270
      mDecrease(console,"WLD_DecreaseSimRate","Decrease the game speed.",
                [this](const ConsoleArgs&) { Adjust(-1); }),                   // 0x108d2b0
      mStep(console,"WLD_SingleStep","Single-step the sim one tick.",
            [this](const ConsoleArgs&) { Submit(true); }),                    // 0x108d2f0
      mPause(console,"WLD_RequestPause","Pause the Sim so we can use WLD_SingleStep",
             [this](const ConsoleArgs&) { Submit(false); }),                  // 0x108d330
      mSpeed(console,"WLD_GameSpeed","Set a new game speed",
             [this](const ConsoleArgs& args) { Speed(args); }) {}             // 0x108d370

void WldSessionConsole::Adjust(int delta) {
    auto* driver=dynamic_cast<CSimDriver*>(mView.session);
    if (!driver || (!mView.frames && !mView.world)) return;
    auto* frames=mView.frames;
    auto* world=mView.world;
    auto* start=frames && frames->services ? frames->services->start:nullptr;
    const bool replay=start ? start->replay:world && world->pad.thirdActive;
    const bool restricted=start ? start->restrictSpeed:world && world->pause.blocked;
    if (!replay && restricted) {
        if (frames) {
            if (!frames->Player().Army(mView.army)) return;
        } else {
            const auto& armies=world->Orders().armies;
            if (mView.army>=armies.size() || !armies[mView.army]) return;
        }
    }
    auto& clients=driver->Clients();
    const auto speed=clients.GameSpeed();
    if (delta>0) {
        if (speed<10) clients.RequestGameSpeed(speed+1);                       // 0xa82b90
    } else if (delta<0) {
        if (speed>-10) clients.RequestGameSpeed(speed-1);                      // 0xa82c50
    } else if (speed) clients.RequestGameSpeed(0);                            // 0xa82bf0
}

void WldSessionConsole::Submit(bool step) {
    auto* driver=dynamic_cast<CSimDriver*>(mView.session);
    if (!driver) ConsolePrint("%s",LOC(mView.lua,"<LOC _No_session>").c_str());
    else if (step) driver->SingleStep();                                      // 0xa83980
    else driver->Pause();                                                     // 0xa83a30
}

void WldSessionConsole::Speed(const ConsoleArgs& args) {
    if (args.size()!=2) {
        ConsolePrint("WLD_GameSpeed <int> - set current game speed");
        return;
    }
    const double parsed=std::atof(args[1].c_str());
    const int speed=parsed>=-0x1p63 && parsed<0x1p63 ? int(std::int64_t(parsed)):0;
    if (auto* driver=dynamic_cast<CSimDriver*>(mView.session))
        driver->Clients().RequestGameSpeed(ui::ReplayControls::Limit(speed)); // 0xa83ae0
}

namespace {
void NoSession(SimConsoleContext& view) {
    ConsolePrint("%s",LOC(view.lua,"<LOC _No_session>").c_str());
}
void ToggleChecks(SimConsoleContext& view) {                                 // 0xa8de50
    auto* services=view.frames ? view.frames->services:nullptr;
    auto* placement=view.world ? &view.world->Services():services ? services->placement:nullptr;
    if (placement) placement->checkPlacement=!placement->checkPlacement;
    else NoSession(view);
}
void SetBeatFraction(SimConsoleContext& view,float value) {                  // 0xa8df00 / 0xa8dfb0
    if (view.frames) view.frames->fraction=value;
    else NoSession(view);
}
}

WldViewCommands::WldViewCommands(Console& registry,SimConsoleContext& view)
    : mSkip(registry,"SkipUIChecks","Don't perform any command validation in UI",
            [&view](const ConsoleArgs&) { ToggleChecks(view); }),            // 0x108d6c0
      mRestart(registry,"WLD_RestartBeat","Restart rendering the current beat.",
               [&view](const ConsoleArgs&) { SetBeatFraction(view,0.f); }),  // 0x108d700
      mAdvance(registry,"WLD_AdvanceBeat","Advance the sim one beat.",
               [&view](const ConsoleArgs&) { SetBeatFraction(view,1.f); }) {} // 0x108d740
} // namespace Moho
