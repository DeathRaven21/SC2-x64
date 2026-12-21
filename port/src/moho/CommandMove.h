#pragma once
#include "AiNavigatorEnums.h"
#include "CommandTask.h"
#include "CUnitCommand.h"
#include "Formation.h"
#include "MathReflect.h"

namespace Moho {
struct NavigationGoal;

class CUnitMoveTask final : public CCommandTask,public Listener<EAiNavigatorEvent>,
                            public Listener<EFormationdStatus>,public Listener<ECommandEvent> {
public:
    CUnitMoveTask()=default;                                                   // 0x6ea330
    CUnitMoveTask(CCommandTask&,const Vector2f&,bool transport,CUnitCommand*,bool fixed,float radius);
    ~CUnitMoveTask() override;                                                 // 0x6ea6d0
    bool Begin();                                                              // 0x6ea480
    int Execute() override;                                                    // 0x6ea960
    void OnEvent(EAiNavigatorEvent) override;                                 // 0x6eab10
    void OnEvent(EFormationdStatus) override {}                               // 0x6eabb0
    void OnEvent(ECommandEvent) override;                                      // 0x6eabc0

    CCommandTask* mParent=nullptr;                                             // +0x54
    Vector2f mGoal{};                                                          // +0x58
    ScopedWeakPtr<CUnitCommand> mCommand;                                       // +0x60
    bool mAbort=true,mTransport=false,mReserved=false,mDone=false;             // +0x68..+0x6b
    bool mFixed=false,mAdjust=false;                                           // +0x6c,+0x6d
    float mRadiusSquared=0;                                                    // +0x70
};

class CUnitFormAndMoveTask final : public CCommandTask,public Listener<EAiNavigatorEvent>,
                                   public Listener<EFormationdStatus>,public Listener<ECommandEvent> {
public:
    CUnitFormAndMoveTask()=default;                                          // 0x6eb1d0
    CUnitFormAndMoveTask(CCommandTask&,const Vector2f&);                       // 0x6eb230
    ~CUnitFormAndMoveTask() override;                                         // 0x6eb2a0
    bool Begin();                                                              // 0x6eb380
    int Execute() override;                                                    // 0x6eb540
    void OnEvent(EAiNavigatorEvent) override;                                 // 0x6eb570
    void OnEvent(ECommandEvent) override;                                      // 0x6eb5f0
    void OnEvent(EFormationdStatus) override {}                               // 0x6eb680

    Vector2f mGoal{};                                                          // +0x54
    bool mDone=false;                                                          // +0x5c
    CUnitCommand* mCommand=nullptr;                                            // +0x60, borrowed
};

bool AbortAfterMove(EUnitCommandType);                                         // 0x6ea910
CUnitMoveTask* CreateMoveTask(CCommandTask&,const gpg::Vector3&,bool transport); // 0x6eb010
CUnitMoveTask* CreateMoveTask(CCommandTask&,const Vector2f&,CUnitCommand*,bool fixed);
CUnitMoveTask* CreateMoveTask(CCommandTask&,const NavigationGoal&,CUnitCommand*,bool fixed);
CUnitMoveTask* CreateMoveWithinTask(CCommandTask&,const gpg::Vector3&,float radius);
CUnitFormAndMoveTask* CreateFormMoveTask(CCommandTask&,const gpg::Vector3&);    // 0x6eb8e0
CUnitFormAndMoveTask* CreateFormMoveTask(CCommandTask&,const Vector2f&);        // 0x6eb960
CUnitFormAndMoveTask* CreateFormMoveTask(CCommandTask&,const NavigationGoal&);  // 0x6eb9c0
} // namespace Moho
