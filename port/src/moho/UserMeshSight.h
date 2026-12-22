#pragma once
#include "IntelGrid.h"
#include "UserEntity.h"

namespace Moho {
class UserArmy;
struct UserArmyContext;
struct SSTIEntityVariableData;

// The player's view can be focused on a different army from the one that
// originally issued its commands. Both indices are ~0u for an observer.
struct UserMeshSight {
    const UserArmyContext& player;
    unsigned focus,local;
    bool fogOfWar;

    bool ShouldReleaseProp(const UserEntity&) const;                            // 0xaac970
    bool VisibleCell(const UserArmy&,IntelCell,unsigned mask) const;           // 0xaa26e0
    bool VisibleAt(const UserArmy&,gpg::Vector3,unsigned mask) const;          // 0xaa3130
    bool VisibleCells(const UserArmy&,gpg::Rect2i vision,gpg::Rect2i water,unsigned mask) const; // 0xaa28a0
    bool VisibleArea(const UserArmy&,gpg::Rect2f) const;                       // 0xaa2b20
    bool VisibleHeightArea(const UserArmy&,gpg::Rect2i) const;                // 0xaa2cf0
    bool Hidden(const UserEntity&,EVisibilityMode,bool shown) const;           // 0xaac440
    void Update(bool& shown,const UserEntity&,const SSTIEntityVariableData&,
                bool hasModel) const;                                        // 0xaac560
};
} // namespace Moho
