#pragma once
#include <memory>

namespace Moho {
class SteamConnObject;
struct GameBrowserHost;

// The host and platform owner are borrowed. Bind and unbind on the menu
// thread while both are alive. In-flight results use the browser's guard.
class GameBrowserSearch {
public:
    explicit GameBrowserSearch(SteamConnObject& provider):mProvider(provider) {}
    ~GameBrowserSearch();
    GameBrowserSearch(const GameBrowserSearch&)=delete;
    GameBrowserSearch& operator=(const GameBrowserSearch&)=delete;
    void Bind(GameBrowserHost&);
    void Unbind();
private:
    struct Binding;
    SteamConnObject& mProvider;
    std::shared_ptr<Binding> mActive;
};
} // namespace Moho
