#pragma once
#include "LuaObject.h"
#include "gpg/TimedMutex.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace Moho {
// The host owns the platform provider. With no provider installed,
// initialization stops after the first diagnostic.
struct GameLightFxHost {
    std::function<bool()> disabled,open;
    std::function<int()> initialize;
    std::function<void()> release,reset,update,close;
    std::function<void(unsigned mask,unsigned color)> light;
};

class GameLightFx {                                                            // 0x18f7468
public:
    struct Color { std::uint8_t r,g,b,a; };
    struct Step { float duration; unsigned color; };
    struct Sequence {                                                         // 0xc97580
        unsigned loops=0;
        std::vector<Step> steps;
        bool active=false;
        unsigned index=0;
        float remaining=0;
        unsigned completed=0;
        void Insert(std::size_t index,Step step);                              // 0xc98810
        void Append(Step step) { Insert(steps.size(),step); }                  // 0xc985d0
    };

    explicit GameLightFx(GameLightFxHost host={});                             // 0xc975e0
    ~GameLightFx();                                                            // 0xc976f0
    GameLightFx(const GameLightFx&)=delete;
    GameLightFx& operator=(const GameLightFx&)=delete;

    // The imported Lua table stays referenced through Shutdown. Destroy
    // the owner before closing its user VM.
    void Initialize(lua_State* user);                                          // 0xc977e0
    void Shutdown();                                                           // 0xc979e0
    void Tick(float elapsed);                                                  // 0xc97a20
    void SetColor(unsigned color);                                             // 0xc97b90
    void SetDefaultColor(unsigned color);                                      // 0xc97bd0
    static Color Unpack(unsigned);                                             // 0xc97c00
    static unsigned Pack(Color);                                               // 0xc97c20
    void StartSequence(const std::string& name);                               // 0xc97c40
    void Reset();                                                              // 0xc98220
    void Restore();                                                            // 0xc98230

    bool Enabled() const { return mEnabled; }
    unsigned CurrentColor() const { return mCurrent; }
    unsigned DefaultColor() const { return mDefault; }
    Sequence Playback() const;
private:
    void Apply();                                                              // 0xc97b70
    GameLightFxHost mHost;
    bool mOpened=false,mEnabled=false;
    unsigned mCurrent=0,mDefault=0;
    LuaObject mDefinitions;
    Sequence mSequence;
    mutable gpg::TimedMutex mMutex;
};
} // namespace Moho
