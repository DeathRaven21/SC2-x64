#pragma once
#include "ProjectPlayback.h"
#include <filesystem>
#include <memory>
#include <string>

namespace Moho::audio {
// A private page shared only with the local PC event runner. The protocol
// is synchronous. Each signal transfers ownership of the frame.
struct PCPlaybackPage {
    static constexpr uint32_t version=0x53430204;
    enum Action : uint32_t { Initialize, Mix, Quit };
    uint32_t protocol,bytes,serial,completed,status;
    Action action;
    uint32_t speakers;
    ProjectFrame frame;
};
static_assert(std::is_trivially_copyable_v<PCPlaybackPage>);

class StockAudioPackage;
std::unique_ptr<ProjectPlayback> OpenPCPlayback(const std::filesystem::path& bin,std::string& error,
                                                unsigned speakers=2,const StockAudioPackage* package=nullptr);
} // namespace Moho::audio
