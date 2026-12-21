#pragma once
#include "PlatoonTask.h"

namespace Moho {
class Unit;
Unit* FirstLiveMember(const CPlatoon&);                                        // 0x8ce1a0

class PlatoonEngineerCaptureTask final : public PlatoonTask {
public:
    PlatoonEngineerCaptureTask()=default;
    PlatoonEngineerCaptureTask(PlatoonTask& parent,Unit* target);              // 0x8cde80
    int Execute() override;                                                   // 0x8ce280
    ScopedWeakPtr<Unit> mBuilder,mTarget;                                      // +0x40,+0x48
};
} // namespace Moho
