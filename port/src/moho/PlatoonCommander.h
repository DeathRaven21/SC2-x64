#pragma once
#include "PlatoonTask.h"

namespace Moho {
class Unit;
class AiSkirmishBase;
class AiSkirmishItem;
class AiSkirmishStrategicManager;

class PlatoonCommanderTask final : public PlatoonTask {
public:
    PlatoonCommanderTask()=default;
    explicit PlatoonCommanderTask(PlatoonTask&);                              // 0x8c7580
    int Execute() override;                                                   // 0x8c7d30
    ScopedWeakPtr<Unit> mCommander,mTarget;                                   // +0x40, +0x48
    float mRadius=95;                                                         // +0x50
    bool mReturning=false,mHunker=false,mOvercharge=false;                      // +0x54..0x56
    bool mEscapePod=false,mRogueNanites=false;                                 // +0x57, +0x58
    std::string mHunkerId,mOverchargeId,mEscapePodId,mNanitesId;               // +0x5c..0xb0
private:
    void Initialize();                                                        // 0x8c7ab0
    void ClearJob(Unit&,AiSkirmishItem*);
    void TryTravel(Unit&,AiSkirmishBase&,AiSkirmishStrategicManager&);
    bool Engage(Unit&,Unit&,AiSkirmishBase&,AiSkirmishStrategicManager&);
    void ChooseJob(Unit&,AiSkirmishBase&,AiSkirmishStrategicManager&);
};

class PlatoonCommanderHeadTask final : public PlatoonTask {
public:
    PlatoonCommanderHeadTask()=default;
    explicit PlatoonCommanderHeadTask(PlatoonTask&);                          // 0x8c9460
    int Execute() override;                                                   // 0x8c9980
    ScopedWeakPtr<Unit> mCommander;                                            // +0x40
    bool mReturning=false;                                                    // +0x48
};
} // namespace Moho
