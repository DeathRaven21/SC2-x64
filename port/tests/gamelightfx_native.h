#pragma once
#include "GameLightFx.h"
#include "ScriptState.h"
#include "gpg/Log.h"
#include "gamelightfx_fixture.h"
#include <optional>
extern "C" {
#include <lua.h>
}

namespace gamelightfx {
struct Capture final:gpg::LogTarget {
    Capture() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);
        Log(text.c_str());
    }
};
struct Native {
    Capture capture;
    Moho::ScriptState vm;
    std::optional<Moho::GameLightFx> fx;
    void Eval(const char* code) { Check(!vm.Run(code,"@lightfx") && !lua_gettop(vm.Get())); }
    Native() { Eval(setup); }
    void Begin() {
        Moho::GameLightFxHost host{Disabled,Open,Initialize,Release,gamelightfx::Reset,Update,Close,Light};
        fx.emplace(std::move(host));
    }
    void End() {
        fx.reset();
        Check(!lua_gettop(vm.Get()));
    }
    void Init() { fx->Initialize(vm.Get()); }
    void Reset() { fx->Reset(); }
    void Restore() { fx->Restore(); }
    void Default(U c) { fx->SetDefaultColor(c); }
    void Set(U c) { fx->SetColor(c); }
    void Tick(float elapsed) { fx->Tick(elapsed); }
    void Stop() { fx->Shutdown(); }
    void Start(const char* name) { fx->StartSequence(name); }
    void Pack(U value) {
        auto c=fx->Unpack(value);
        Color(c.r,c.g,c.b,c.a,fx->Pack(c));
    }
    void Dump(bool all) {
        auto s=fx->Playback();
        State(fx->Enabled(),fx->CurrentColor(),fx->DefaultColor(),s.loops,s.active,
              s.index,Bits(s.remaining),s.completed,U(s.steps.size()));
        if (all) for (auto& item:s.steps) Item(Bits(item.duration),item.color);
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace gamelightfx
