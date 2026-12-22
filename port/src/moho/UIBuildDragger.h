#pragma once
#include "UserWorldView.h"
#include "MauiInputSettings.h"
#include "UserWorldSettings.h"
#include "BuildTemplate.h"

namespace Moho {
namespace draw { struct Camera; }
// The input host converts screen samples to WorldCursor before handing them
// to the active gesture. Both ends initially coincide at the press position.
class UIBuildDragger {
public:
    UIBuildDragger(UserOrderContext&,UserWorldView&,WorldOrderServices&);      // 0xa21b70
    void Motion(const WorldCursor&);                                          // 0xa21c80, 0xa21e10
    void End(const WorldCursor&,unsigned modifiers,bool controller);
    void End(const WorldCursor& cursor,unsigned modifiers) { End(cursor,modifiers,mServices.controller); }
    void Commit(const WorldCursor&,unsigned modifiers);                      // 0xa21f80
    bool FindSite(const RUnitBlueprint&,SCoordsVec2,BuildSite&) const;         // 0xab9130

    bool FindSiteAtCell(const RUnitBlueprint&,SOCellPos,BuildSite&) const;      // 0xab9080
    bool OffsetSite(const RUnitBlueprint&,SCoordsVec2,int dx,int dz,BuildSite&) const; // 0xab90f0
    bool SnapDeposit(const RUnitBlueprint&,gpg::Vector3,BuildSite&) const;     // 0xab9330

    const draw::Camera* mCamera=nullptr;
    unsigned mDisplayWidth=0;
    inline static float& mSnapFactor=UserWorldSettings::resourceBuildRange;

    gpg::Vector3 mStart,mEnd;
    UserSelection& mBuilders;                                                  // view +0x4d8
    inline static bool& mAppend=MauiInputSettings::autoAppendMode;              // 0x18ca544
    inline static float& mSearchRadius=UserWorldSettings::maxSnapDistance;
    std::function<void()> mAfterIssue;                                        // +0x2c
    int mKey=0;
private:
    UserOrderContext& mOrders;
    UserWorldView& mView;
    WorldOrderServices& mServices;
};
} // namespace Moho
