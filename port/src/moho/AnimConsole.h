#pragma once
#include "AniActor.h"
#include "AimManipulator.h"
#include "ConsoleVariables.h"

namespace Moho {

// 0x106ab30..0x106ac70. The console variables borrow the animator's storage.
struct AnimCommands {
    explicit AnimCommands(Console& c)
        : mDisable(c,"anim_Disable","Disable animations",AnimSettings::disable),
          mBias(c,"anim_SkeletalLodBias","Set the skeletal LOD bias",AnimSettings::skeletalLodBias),
          mLod(c,"anim_DisableSkeletalLOD","Disable skeletal LODing",AnimSettings::disableSkeletalLOD),
          mSparse(c,"anim_DisableSparseSampling","Disable sparse bone sampling of anims",AnimSettings::disableSparseSampling),
          mInput(c,"anim_DisableManipulatorInput","Disable anim manipulator input",AnimSettings::disableManipulatorInput),
          mSkeletons(c,"ren_ShowSimSkeletons","",CAniActor::showSkeletons),
          mNames(c,"ren_ShowSimBoneNames","Show bone names",CAniActor::showBoneNames),
          mDebugBallistics(c,"dbg_Ballistics","Draw ballistic debug stuff.",CAimManipulator::debugBallistics),
          mDebugAim(c,"dbg_AimManipulator","Draw Aim Manipulator debug stuff.",CAimManipulator::debugAim),
          mAlternate(c,"UseAltBallistics","Use alternate method of calculating gravity modified ballistic trajectories",
                     CAimManipulator::useAltBallistics) {}
private:
    TConVar<bool> mDisable;
    TConVar<float> mBias;
    TConVar<bool> mLod,mSparse,mInput,mSkeletons,mNames;
    TConVar<bool> mDebugBallistics,mDebugAim,mAlternate;                       // 0x1074cd0..0x1074d90
};

} // namespace Moho
