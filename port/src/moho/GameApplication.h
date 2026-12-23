#pragma once
#include "IWinApp.h"
#include <array>
#include <functional>

namespace Moho {
class WSupComFrame;
class CallTracker;
struct GameDisplayHost;
struct GameApplicationLifecycle;
struct GameApplicationFrame;

// One slot is reserved to distinguish empty and full. Frame() adds a
// sample before looking up the upper middle element in sorted order.
class FrameDurations {
    std::array<float,10> samples{};
    unsigned first=0,last=0;
    static unsigned Next(unsigned i) { return (i+1)%10; }
public:
    FrameDurations()=default;                                                  // 0xc9e910
    ~FrameDurations() { Clear(); }                                              // 0xc9e950 / 0xca2a50
    unsigned Count() const { return (last+10-first)%10; }
    void Clear() { first=last=0; }                                              // 0xca2da0
    void Push(float seconds);                                                   // 0xca29a0
    float Median() const;                                                      // 0xca29e0
};

struct GameApplicationHost {
    GameDisplayHost* display=nullptr;
    std::function<std::int64_t()> ticks;
    std::function<bool()> initialize;
    std::function<void()> frame,shutdown;
    GameApplicationLifecycle* lifecycle=nullptr;
    GameApplicationFrame* frames=nullptr;
};

// The launcher owns the platform services. Windows outlive the calls that
// consume their activation state, including the application message loop.
class CScApp final : public IWinApp {
    GameApplicationHost& host;
public:
    CScApp(const CommandLine&,ResourceManager&,DiskBootstrapServices,OpenLog,
           GameApplicationHost&);                                              // 0xc9a1b0
    ~CScApp() override;                                                         // 0xc9e9c0 / 0xc9e8f0
    bool Initialize() override { return host.initialize && host.initialize(); }
    void Frame() override;                                                      // 0xc9e030
    void Shutdown() override;                                                   // 0xc9da60
    bool CreateInput();                                                         // 0xc9d9d0
    bool BlockSystemKeys() const override;                                       // 0xc9a2e0

    unsigned screenSaver=0;                                                     // +44
    bool commandsRun=false,minimized=false;                                     // +48, +49
    WSupComFrame* mainWindow=nullptr;
    WSupComFrame* secondaryWindow=nullptr;                                      // +4c, +50
    bool firstFrame=true;                                                       // +54
    std::int64_t previousTicks;                                                 // +58
    FrameDurations durations;                                                   // +60
    std::unique_ptr<CallTracker> tracker;                                      // +94
    std::array<unsigned char,16> product;                                       // 0x18ca658
};
} // namespace Moho
