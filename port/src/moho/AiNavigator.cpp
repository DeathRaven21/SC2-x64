#include "AiNavigator.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "Unit.h"
#include <cstring>

namespace Moho {
void CAiNavigatorImpl::SetMoving(bool moving) noexcept {
    auto* agent=mUnit ? mUnit->mNavigationAgent:nullptr;
    if (agent) agent->mMotionFlags=std::uint8_t((agent->mMotionFlags&0xfeu)|unsigned(moving));
}

void CAiNavigatorAir::SetMoving(bool moving) noexcept {
    if (moving) mUnknown84=false;
    CAiNavigatorImpl::SetMoving(moving);
}

bool CAiNavigatorImpl::IsMoving() const {
    auto* agent=mUnit ? mUnit->mNavigationAgent:nullptr;
    return agent && (agent->mMotionFlags&1);
}

Vector2f CAiNavigatorImpl::GoalPosition() const {
    // Original FLD/FSTP quiets signaling NaNs, keeping the sign and payload.
    auto copy=[](float value) {
        unsigned bits;
        std::memcpy(&bits,&value,4);
        if ((bits&0x7fffffff)>0x7f800000) bits|=0x400000;
        std::memcpy(&value,&bits,4);
        return value;
    };
    return {copy(mGoal.x),copy(mGoal.z)};
}

SOCellPos CAiNavigatorAir::GoalCell() const {
    return TruncatedCell(mGoal);
}

bool CAiNavigatorImpl::GetSpeedThroughGoal() const {
    auto* agent=mUnit ? mUnit->mNavigationAgent:nullptr;
    return agent && (agent->mFlags&1);
}

void CAiNavigatorImpl::SetSpeedFlag(bool through,float value) {
    auto* agent=mUnit ? mUnit->mNavigationAgent:nullptr;
    if (!agent) return;
    agent->mFlags=std::uint8_t((agent->mFlags&0xfeu)|unsigned(through));
    agent->mUnknown6C=value;
    if (through) agent->mUnknown50=0;
}

void CAiNavigatorLand::SetSpeedThroughGoal(bool through) {
    SetSpeedFlag(through,through ? 2.5f : .5f);                                // 0x1520538, 0x133f7e8
}

void CAiNavigatorAir::SetSpeedThroughGoal(bool through) {
    SetSpeedFlag(through,through ? 8.0f : 1.0f);                               // 0x133d8e4, 0x133d7c0
}
} // namespace Moho
