#include "AniPose.h"
#include "BlueprintType.h"

namespace Moho {
namespace {
using namespace gpg;

void Define(BlueprintType<CAniPose>& type) {                                 // 0x5edd30
    type.Copyable(); // 0x5fa010, 0x5f6550, 0x5f6660
}
} // namespace

void ANIPOSE_RegisterTypes() {
    static BlueprintType<SAnimInterp> interp("SAnimInterp",".?AUSAnimInterp@Moho@@",
                                             [](auto& t) { t.Defaults(); });
    static BlueprintType<SUserThreadAnim> user("SUserThreadAnim",".?AUSUserThreadAnim@Moho@@",
                                               [](auto& t) { t.Defaults(); });
    static BlueprintType<CAniPose> pose("CAniPose",".?AVCAniPose@Moho@@",Define);
    static BlueprintType<CAniPoseBone> bone("CAniPoseBone",".?AVCAniPoseBone@Moho@@",nullptr);
}
} // namespace Moho
