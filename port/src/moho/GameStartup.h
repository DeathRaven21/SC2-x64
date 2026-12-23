#pragma once
#include "GameCommand.h"
#include <cstdint>

namespace Moho {
class CommandLine;
class SavedGameSession;
class ReplaySessionBinding;
class SessionLaunchQueue;
struct SpecialDirectories;

// The caller supplies the UI state and all platform-facing actions. The
// session owners, queue and optional path resolver are borrowed.
struct GameStartup {
    GameCommand game;
    std::function<void()> showDebugger,ensureUser,splash;
    std::function<void(const char*)> execute;
    std::function<void(std::uint64_t)> invite;
    ReplaySessionBinding* replays=nullptr;
    SavedGameSession* saves=nullptr;
    SessionLaunchQueue* launches=nullptr;
    const SpecialDirectories* paths=nullptr;
    // A player with a private file browser may retain its own validated
    // replay stream or saved slot instead of queuing a second reader.
    std::function<bool(const std::string&)> openReplay;
    std::function<bool(const std::string&,bool campaign)> openSave;

    void Run(const CommandLine&) const;                                        // 0xc9a520
private:
    bool StartMap(const char*,bool) const;
    bool Replay(const std::string&) const;
    bool Load(std::string,bool campaign) const;
    void Failure(const char* format,const std::string& path) const;
};
} // namespace Moho
