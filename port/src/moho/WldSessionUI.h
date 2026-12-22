#pragma once
#include "SessionPhase.h"
#include "UISceneTextures.h"
#include <functional>

namespace Moho {
class IClientManager;
class IWldUIProvider;
class SessionLaunchQueue;

// State shared by the loading, preparation and waiting phases of one world.
// Advance returns true when the outer session loop can continue this frame.
class WldSessionUI {
public:
    WldSessionUI(SessionPhase& state,SessionLaunchQueue& launches)
        : phase(state),queue(launches) {}
    std::function<IWldUIProvider*()> provider;
    ui::SceneTextures textures;
    ID3DDeviceResources* resources=nullptr;
    std::function<void()> attach,poll,release,sampleMemory;
    std::function<void()> showTimeout,hideTimeout;                             // 0xaf1160, 0xaf11d0

    bool Advance(IClientManager&);
    bool ExitRequested();
    void UpdateTimeouts(IClientManager*);                                     // 0xa81e30
    IWldUIProvider* Current() const { return provider?provider():nullptr; }
private:
    bool LoadMaui();                                                          // 0xa81a40
    bool LoadScenes();                                                        // 0xa81b10
    bool Prepare(IClientManager&);                                            // 0xa81c50
    bool Ready(IClientManager&);                                              // 0xa81d30
    bool Waiting(IClientManager&);                                            // 0xa81e80
    void Start();                                                             // 0xa814f0

    SessionPhase& phase;
    SessionLaunchQueue& queue;
    bool loadingMaui=false;                                                   // 0x18ca5e7
    bool loadingScenes=false;                                                 // 0x18ca634
    bool timedOut=false;                                                      // 0x1937204
};

} // namespace Moho
