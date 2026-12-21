#pragma once
#include "CommandTask.h"
#include "CUnitCommand.h"

namespace Moho {
class CUnitCaptureTask final : public CCommandTask, public Listener<ECommandEvent> {
public:
    CUnitCaptureTask()=default;                                               // 0x6cedf0
    CUnitCaptureTask(CCommandTask&,Entity&);                                   // 0x6cee40
    ~CUnitCaptureTask() override;                                             // 0x6cfe50
    int Execute() override;                                                   // 0x6cf2a0
    void SetActive(bool);                                                     // 0x6cfab0
    bool OverCap() const;                                                     // 0x6cfcd0
    void OnEvent(ECommandEvent) override;                                     // 0x6cfd60

    CUnitCommand* mCommand=nullptr;                                            // +0x3c
    ScopedWeakPtr<Entity> mTarget;                                            // +0x40
    bool mActive=false;                                                       // +0x48
    int mProgress=0,mRequired=1;                                              // +0x4c, +0x50
    float mRange=10;                                                          // +0x54
private:
    enum State { Approach, InRange, Ready, Capture, Complete };
    bool LostContact(Entity&) const;
    int Stop(EAiResult);
};
// Shares the capture fields and listener layout. Its range checks, time
// multiplier and the ownership result on teardown are specific to sacrifice.
class CUnitSacrificeCaptureTask final : public CCommandTask, public Listener<ECommandEvent> {
public:
    CUnitSacrificeCaptureTask()=default;                                       // 0x6f5d40
    CUnitSacrificeCaptureTask(CCommandTask&,Entity&);                          // 0x6f5d90
    ~CUnitSacrificeCaptureTask() override;                                     // 0x6f6b50
    int Execute() override;                                                   // 0x6f61f0
    void SetActive(bool);                                                     // 0x6f6840
    void OnEvent(ECommandEvent) override;                                     // 0x6f6a60

    CUnitCommand* mCommand=nullptr;                                            // +0x3c
    ScopedWeakPtr<Entity> mTarget;                                            // +0x40
    bool mActive=false;                                                       // +0x48
    int mProgress=0,mRequired=1;                                              // +0x4c, +0x50
    float mRange=10;                                                          // +0x54
private:
    enum State { Approach, InRange, Ready, Capture, Complete };
};
} // namespace Moho
