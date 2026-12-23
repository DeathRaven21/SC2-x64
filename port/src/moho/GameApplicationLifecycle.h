#pragma once
#include "gpg/Input.h"
#include <functional>

namespace Moho {
class CScApp;
class CUserPrefs;
class GameWindows;
class WSupComFrame;
struct GameDisplayHost;

// Callbacks release objects owned by the launcher. A missing optional
// shutdown callback means that subsystem was not created.
struct GameApplicationLifecycle {
    std::function<gpg::ial::Device*(gpg::ial::DeviceContext&)> createInput=gpg::ial::Device::Create;
    std::function<void()> destroyInput=gpg::ial::Device::Destroy;
    gpg::ial::Device* input=nullptr;                                            // CScApp +90
    std::function<void(unsigned)> restoreScreenSaver;
    std::function<void()> shutdownWorld,shutdownFrontend,releaseUI,clearScenes,shutdownLoader;
    std::function<void()> shutdownMovies,shutdownGraphics,releaseMixer,finishAudioProfile;
    CUserPrefs* prefs=nullptr;
    GameWindows* windows=nullptr;
    std::function<void(WSupComFrame&)> releaseFrame;

    bool CreateInput();
    void Shutdown(CScApp&,GameDisplayHost*);
};
} // namespace Moho
