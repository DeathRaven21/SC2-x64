#include "GameLightFx.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "ScriptColor.h"
#include "SimVectorCount.h"
#include "gpg/Log.h"
#include <utility>

namespace Moho {
GameLightFx::GameLightFx(GameLightFxHost host):mHost(std::move(host)) {}
GameLightFx::~GameLightFx() { Shutdown(); }

void GameLightFx::Initialize(lua_State* user) {
    if (mHost.disabled && mHost.disabled()) return;
    try {
        gpg::LOG_Printf("GameLightFx - Initializing");
        mOpened=mHost.open && mHost.open();
        if (!mOpened) return;
        gpg::LOG_Printf("GameLightFx - DLL Loaded");
        if (!mHost.initialize || mHost.initialize()) return;
        gpg::LOG_Printf("GameLightFx - Initialization successful");
        if (!user) throw LuaRuntimeError("No user Lua state");
        mDefinitions=LuaImportedField(user,"/lua/common/LightFX.lua","lightfx");
        mEnabled=true;
        Reset();
        Restore();
    } catch (...) {                                                            // 0xc979be
        mEnabled=false;
    }
}

void GameLightFx::Shutdown() {
    if (mOpened) {
        if (mEnabled) {
            Reset();
            if (mHost.release) mHost.release();
        }
        // The PC retains the handle. A provider can receive close again
        // when an explicitly disabled owner is destroyed.
        if (mHost.close) mHost.close();
    }
    mEnabled=false;
}

void GameLightFx::Apply() {
    if (mHost.light) mHost.light(0x07ffffff,mCurrent);
    if (mHost.update) mHost.update();
}
void GameLightFx::Reset() {
    if (mEnabled && mHost.reset) mHost.reset();
}
void GameLightFx::Restore() {
    mCurrent=mDefault;
    if (mEnabled) Apply();
}
void GameLightFx::SetDefaultColor(unsigned color) {
    mDefault=color;
    Restore();
}
GameLightFx::Color GameLightFx::Unpack(unsigned value) {
    return {std::uint8_t(value>>16),std::uint8_t(value>>8),
            std::uint8_t(value),std::uint8_t(value>>24)};
}
unsigned GameLightFx::Pack(Color c) {
    // The PC writes the red channel to both high color bytes.
    return (unsigned(c.a)<<24)|(unsigned(c.r)*0x10100u)|c.b;
}
void GameLightFx::SetColor(unsigned color) {
    auto c=Unpack(color);
    std::swap(c.r,c.b);
    mCurrent=Pack(c);
    if (mEnabled) Apply();
}

void GameLightFx::Sequence::Insert(std::size_t index,Step step) {
    if (index>steps.size()) throw std::out_of_range("light sequence insertion");
    if (steps.size()==steps.capacity())
        steps.reserve(SimVectorAppendCapacity<8>(steps.size()));
    steps.insert(steps.begin()+index,step);
}
GameLightFx::Sequence GameLightFx::Playback() const {
    std::lock_guard lock(mMutex);
    return mSequence;
}
void GameLightFx::StartSequence(const std::string& name) {
    if (!mEnabled) return;
    std::lock_guard lock(mMutex);
    auto definition=LuaRawField(mDefinitions,name.c_str());
    if (!LuaIsTable(definition)) return;
    Sequence next;
    auto* L=definition.State();
    auto loops=LuaRawField(definition,"loops").PushArgument();
    next.loops=unsigned(loops.ToInteger());
    LuaPop(L,1);
    for (unsigned i=1;;++i) {
        auto item=LuaRawField(definition,("item_"+std::to_string(i)).c_str());
        if (!LuaIsTable(item)) break;
        float duration=LuaRawField(item,"duration").PushArgument().ToNumber();
        LuaPop(L,1);
        auto* value=LuaRawField(item,"color").PushArgument().ToString();
        std::string color=value?value:"";
        LuaPop(L,1);
        next.Append({duration,color=="default"?mDefault:SCR_Color(color)});
    }
    if (next.steps.empty()) return;
    mSequence=next;                                                            // 0xc981f0
    mSequence.active=true;
}

void GameLightFx::Tick(float elapsed) {
    std::lock_guard lock(mMutex);
    auto& s=mSequence;
    if (!s.active || s.index>=s.steps.size()) return;
    s.remaining-=elapsed;
    if (!(s.remaining<=0)) return;
    // A single transition consumes the frame, discarding any excess time.
    s.remaining=s.steps[s.index].duration;
    mCurrent=s.steps[s.index].color;
    if (mEnabled) Apply();
    if (++s.index<s.steps.size()) return;
    if (++s.completed==s.loops) {
        s.active=false;
        Restore();
    } else s.index=0;
}
} // namespace Moho
