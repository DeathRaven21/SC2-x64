#pragma once
#include "PlatoonTask.h"

namespace Moho {
class Unit;

class PlatoonMagnetTask final : public PlatoonTask {
public:
    PlatoonMagnetTask()=default;
    explicit PlatoonMagnetTask(PlatoonTask& parent); // 0x8d6720
    int Execute() override; // 0x8d6b00

    ScopedWeakPtr<Unit> mUnit; // +0x40
};

class PlatoonAegisTask final : public PlatoonTask {
public:
    PlatoonAegisTask()=default;
    explicit PlatoonAegisTask(PlatoonTask& parent); // 0x8d6e30
    int Execute() override; // 0x8d7210

    ScopedWeakPtr<Unit> mUnit; // +0x40
};

class PlatoonMassFabTask final : public PlatoonTask {
public:
    PlatoonMassFabTask()=default;
    explicit PlatoonMassFabTask(PlatoonTask& parent); // 0x8d7400
    int Execute() override; // 0x8d77e0

    ScopedWeakPtr<Unit> mUnit; // +0x40
};

class PlatoonIlluminatorTask final : public PlatoonTask {
public:
    PlatoonIlluminatorTask()=default;
    explicit PlatoonIlluminatorTask(PlatoonTask& parent); // 0x8dd8d0
    int Execute() override; // 0x8ddcb0

    ScopedWeakPtr<Unit> mUnit; // +0x40
};
} // namespace Moho
