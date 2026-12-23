#include "GameApplicationLifecycle.h"
#include "CallTracker.h"
#include "CommandLine.h"
#include "GameApplication.h"
#include "GameWindows.h"
#include "RenderViewport.h"
#include "UserPrefs.h"

namespace Moho {
bool GameApplicationLifecycle::CreateInput() {
    gpg::ial::DeviceContext context(gpg::ial::DeviceContext::XInput);
    input=createInput?createInput(context):nullptr;
    return input!=nullptr;
}

void GameApplicationLifecycle::Shutdown(CScApp& app,GameDisplayHost* display) {
    if (restoreScreenSaver) restoreScreenSaver(app.screenSaver);
    // On PC this sequence explicitly stopped the tracker before deleting it.
    // The native owner's destructor stops it and releases each handle once.
    app.tracker.reset();
    if (shutdownWorld) shutdownWorld();
    if (shutdownFrontend) shutdownFrontend();
    if (releaseUI) releaseUI();
    if (clearScenes) clearScenes();
    if (shutdownLoader) shutdownLoader();
    if (shutdownMovies) shutdownMovies();
    if (shutdownGraphics) shutdownGraphics();
    if (display) display->mainWindow=nullptr;
    WRenViewport::Set(nullptr);
    if (releaseMixer) {
        releaseMixer();
        if (app.Arguments().Find("/profileaudio") && finishAudioProfile) finishAudioProfile();
    }
    if (prefs && prefs->HasFile()) prefs->Save();
    if (windows) windows->Shutdown();
    else if (releaseFrame) {
        if (app.mainWindow) releaseFrame(*app.mainWindow);
        app.mainWindow=nullptr;
        if (app.secondaryWindow) releaseFrame(*app.secondaryWindow);
        app.secondaryWindow=nullptr;
    }
    if (display && display->clip) display->clip(nullptr);
    if (input) {
        if (destroyInput) destroyInput();
        input=nullptr;
    }
}
} // namespace Moho
