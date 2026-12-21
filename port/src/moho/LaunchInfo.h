#pragma once
#include "BVIntSet.h"
#include "STIMap.h"
#include "gpg/Archive.h"
#include <string>
#include <vector>

namespace Moho {

struct ArmyLaunchInfo {
    BVIntSet mCommandSources;                                                   // 0x5e4af0
};

struct LaunchCommandSource {
    unsigned mIndex=0;
    std::string mName;
    unsigned mId=0;
};

struct LaunchInfoNew;
struct LaunchInfoLoad;

struct LaunchInfoBase {
    LaunchInfoBase()=default;                                                    // 0x5e4ef0
    virtual ~LaunchInfoBase()=default;                                           // 0x5e4fc0
    virtual LaunchInfoNew* AsNew() { return nullptr; }                           // 0x5e4b10
    virtual LaunchInfoLoad* AsLoad() { return nullptr; }                         // 0x5e4b20
    virtual std::shared_ptr<LaunchInfoNew> Restart() const=0;

    unsigned mUnknown04=0;
    std::unique_ptr<STIMap> mMap;                                               // +0x08
    std::string mScenarioMods,mScenarioInfo;                                    // +0x0c,+0x28
    std::vector<ArmyLaunchInfo> mArmies;                                        // +0x44
    std::vector<LaunchCommandSource> mCommandSources;                           // +0x54
    int mUnknown64=0,mUnknown68=-1;
    std::string mUnknown6c;
    bool mUnknown88=false;
    unsigned mUnknown8c=255,mUnknown90=1,mUnknown94=255;
    bool mUnknown98=false;
};

struct LaunchInfoNew final : LaunchInfoBase {
    LaunchInfoNew* AsNew() override { return this; }                             // 0x5e4b30
    std::shared_ptr<LaunchInfoNew> Restart() const override;                      // 0x5e53d0

    unsigned mUnknown9c=0;
    std::vector<std::string> mTeamInfo;                                         // +0xa0
    unsigned mRandomSeed=0;                                                      // +0xb0
};

struct LaunchInfoLoad final : LaunchInfoBase {
    LaunchInfoLoad* AsLoad() override { return this; }                           // 0x5e4b40
    std::shared_ptr<LaunchInfoNew> Restart() const override { return mOriginal; } // 0x5e4b50

    std::unique_ptr<gpg::ReadArchive> mArchive;                                 // +0x9c
    std::shared_ptr<void> mUnknownA0;
    std::shared_ptr<LaunchInfoNew> mOriginal;                                    // +0xa8
};

void LAUNCH_RegisterReflection();

} // namespace Moho
