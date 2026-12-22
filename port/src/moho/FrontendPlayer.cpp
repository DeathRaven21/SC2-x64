#include "FrontendPlayer.h"
#include "UserPrefs.h"

namespace Moho {
gpg::ByteString FrontendPlayer::PlatformName() const {
    gpg::ByteString result;
    if (platform)
        result.Assign(displayName(userID()).c_str());
    else
        result.Assign("unknown");
    return result;
}

std::string FrontendPlayer::Name() const {
    if (platform) return PlatformName().Text();
    if (prefs) {
        int index=prefs->ReadInt("profile.current",0);
        auto name=prefs->ReadString("profile.profiles["+std::to_string(index)+"].Name",{});
        if (!name.empty()) return name.c_str();
    }
    return "Player";
}
} // namespace Moho
