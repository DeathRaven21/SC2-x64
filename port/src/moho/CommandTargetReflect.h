#pragma once
#include "CUnitCommand.h"

namespace Moho {
// CAiTarget is the reflected name of the target held by a live command.
// EAiTargetType and the snapshot enum use distinct archive descriptors.
using CAiTarget=SCommandTarget;
enum EAiTargetType : int { AITARGET_None=0, AITARGET_Entity=1, AITARGET_Ground=2 };
void TARGET_RegisterReflection();
} // namespace Moho
