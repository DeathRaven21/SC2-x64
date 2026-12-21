#pragma once
#include "PlatoonTask.h"
#include "AiLuaEnums.h"
#include "gpg/Geometry.h"
#include <string>

namespace Moho {
class Unit;
class CAiBrain;
class RAiSkirmishEngineerBlueprint;

class PlatoonEngineerBuildTask final : public PlatoonTask {
public:
    PlatoonEngineerBuildTask()=default;
    explicit PlatoonEngineerBuildTask(PlatoonTask&);                          // 0x8cbab0
    int Execute() override;                                                   // 0x8cc050

    ScopedWeakPtr<Unit> mBuilder;                                              // +0x40
    gpg::Vector3 mSite{},mFacing{},mPrevious{};                               // +0x48,+0x54,+0x60
    std::string mBuilding;                                                     // +0x6c
    int mAttempts=0;                                                          // +0x88
private:
    int Plan(CAiBrain&,Unit&,const RAiSkirmishEngineerBlueprint&);
    int Place(CAiBrain&,Unit&);
    int Monitor(CAiBrain&,Unit&);
    bool Capture(CAiBrain&,Unit&);
};
} // namespace Moho
