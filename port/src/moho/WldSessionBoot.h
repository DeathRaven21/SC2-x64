#pragma once
#include "GameRulesImpl.h"
#include "WldSessionLoader.h"

namespace gpg { class BdfIO; }
namespace Moho {
struct ID3DDeviceResources;

// Callable for CWldSessionLoaderImpl. The services must remain available
// until shutdown. A supplied BDF reader must also outlive the loaded map.
struct WldSessionBoot {
    LuaInitGroups& groups;
    RuleStartup rules{};
    ID3DDeviceResources* resources=nullptr;
    gpg::BdfIO* reader=nullptr;
    std::function<void(unsigned)> wait{};
    void (*preload)(const char*)=nullptr;
    bool operator()(const std::string& mapName,const std::string& encodedMods,
                    CBackgroundTaskControl&,WldSessionLoad&) const;             // 0xa7f820
};
} // namespace Moho
