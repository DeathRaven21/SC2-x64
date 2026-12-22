#pragma once
#include "../src/moho/MohoApp.h"
#include <cstdlib>

namespace drivertest {
struct App : Moho::MohoAppHost {
    bool BeginInput() override { std::abort(); }
    void EndInput() override { std::abort(); }
    bool StartGui() override { std::abort(); }
    void CheckGuiVersion(int,int,bool) override { std::abort(); }
    void ConstructGuiApp() override { std::abort(); }
    void DestroyGuiApp() override { std::abort(); }
    bool QueryPlatform(unsigned&) override { std::abort(); }
    void InitializeControls() override { std::abort(); }
    void InitializeCom() override { std::abort(); }
    void InitializeSymbols() override { std::abort(); }
    void InitializeExceptions() override { std::abort(); }
    void RequestExit(unsigned) override { std::abort(); }
    void FloatControl(unsigned,unsigned) override { std::abort(); }
    void SleepAlertable(unsigned) override { std::abort(); }
    bool Pending() override { std::abort(); }
    void Dispatch() override { std::abort(); }
    bool ProcessIdle() override { std::abort(); }
    void ShutdownManagedWindows() override { std::abort(); }
    void ShutdownSymbols() override { std::abort(); }
    void OnExit() override { std::abort(); }
    void StopGui() override { std::abort(); }
};
} // namespace drivertest
