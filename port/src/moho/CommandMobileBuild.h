#pragma once
#include "BuildTaskHelper.h"
#include "CUnitCommand.h"
#include "CommandTask.h"

namespace Moho {
class CUnitMobileBuildTask final : public CCommandTask,public Listener<ECommandEvent> { // 0x1369110
public:
    CUnitMobileBuildTask()=default;                                           // 0x6c0a90
    CUnitMobileBuildTask(CCommandTask&,RUnitBlueprint&,const gpg::Vector3&,
                         const Quaternionf&,const gpg::Vector3&);             // 0x6c0bb0
    ~CUnitMobileBuildTask() override;                                         // 0x6c1140
    int Execute() override;                                                   // 0x6c1d60
    void OnEvent(ECommandEvent) override;                                     // 0x6c2ad0

    CBuildTaskHelper mBuild;                                                  // +0x3c
    CUnitCommand* mCommand=nullptr;                                           // +0x7c
    RUnitBlueprint* mBlueprint=nullptr;                                        // +0x80
    gpg::Vector3 mPosition{};
    Quaternionf mOrientation{1,0,0,0};
    gpg::Vector3 mRallyOffset{};
    int mBlocked=0,mRetries=0;
    ScopedWeakPtr<Unit> mTarget;                                              // +0xb4
    ScopedWeakPtr<Entity> mWreck;                                             // +0xbc
    gpg::Rect2i mArea{};
    gpg::Rect2f mSkirt{};
private:
    void SetPosition(const gpg::Vector3&);
    void Approach();
    int Build();
    void Finish(Unit&);
};
} // namespace Moho
