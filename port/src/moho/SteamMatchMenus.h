#pragma once
#include "GSMLobby.h"
#include "SteamConnObject.h"

namespace Moho {
class MainMenu;
class RankedMenu;
struct MainMenuHost;
struct RankedMenuHost;

// The hosts outlive these bindings. The menu controllers and providers may
// be replaced or released independently. Each new lobby gets its own route.
class SteamMatchMenus {
public:
    SteamMatchMenus(MainMenuHost&,std::weak_ptr<MainMenu>,
                    RankedMenuHost&,std::weak_ptr<RankedMenu>);
    ~SteamMatchMenus();
    SteamMatchMenus(const SteamMatchMenus&)=delete;
    SteamMatchMenus& operator=(const SteamMatchMenus&)=delete;
    GSMLobby::Factories::SteamForLink Factory(SteamConnObject::Services) const;
private:
    struct Bindings;
    std::unique_ptr<Bindings> mBindings;
};
} // namespace Moho
