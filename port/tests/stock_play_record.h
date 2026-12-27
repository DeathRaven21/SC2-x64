#pragma once
#include "stock_replay_session.h"
#include "../src/moho/GameSessionManager.h"
#include <optional>
#include <filesystem>
#include <string>
#include <utility>

namespace stockplay {
// One local PC skirmish. Own this alongside the pending menu launch,
// through stocksave::Run. With no explicit private filename, recording
// stays in memory until the player asks for a copy.
class MatchRecording {
    stockreplay::Recorder stream;
    std::optional<std::string> output;
    const char* suffix;
    Moho::SessionLaunch* pending=nullptr;
    bool wanted=false,started=false;
    std::string error;
public:
    static bool Eligible(const Moho::SessionLaunch* launch) {
        // WldSession::Loading checks the record flag and a fresh launch.
        // This adapter serves only offline skirmishes. AI seats share
        // the local source and are not extra client connections.
        if (!launch || !launch->mFlag24 || launch->mReplay ||
            !launch->mInfo || !launch->mInfo->AsNew() ||
            !launch->mManager || launch->mManager->IsCampaign() ||
            !launch->mClients || launch->mClients->ClientCount()!=1 ||
            launch->mLocalIndex!=0) return false;
        auto* local=launch->mClients->LocalClient();
        return local && local->mCommandSource==launch->mLocalIndex;
    }

    explicit MatchRecording(Moho::SessionLaunch* launch,const char* name=nullptr,bool dlc=false)
        :suffix(dlc?".SC2ReplayDLC":".SC2Replay") {
        if (!Eligible(launch)) return;
        wanted=true;
        if (name) output=name;
        // Preserve the map path and the original serialized options,
        // source masks and teams before boot consumes the menu launch.
        if (stream.Capture(*launch->mInfo->AsNew(),launch->mName)) pending=launch;
        else launch->mFlag24=false;
    }

    // Call before Session::Prepare publishes the opening frame.
    // A recording failure must leave the skirmish playable.
    bool Attach(stockworld::Session& world) {
        if (!wanted) return true;
        auto* launch=std::exchange(pending,nullptr);
        if (!launch) return started;
        if (world.client.launch!=launch->mInfo.get() || world.launch.replay ||
            world.db.mSource!=launch->mLocalIndex) error="Wrong client for this replay.";
        else started=stream.Start(output?output->c_str():nullptr,world.client);
        world.launch.createReplay=launch->mFlag24=started;
        return started;
    }
    bool Recording() const { return stream.Recording(); }
    // Keep the original default stem for a fresh preview. Previously saved
    // recordings share this directory with manual copies, including empty
    // placeholders. Pick an unused name and let CREATE_NEW guard the race.
    const char* Extension() const { return suffix; }
    std::string SaveLast() {
        namespace fs=std::filesystem;
        if (!Beats()) return {};
        std::error_code ec;
        for (unsigned i=0;i<10000;++i) {
            std::string name="LastGame";
            if (i) name+="_"+std::to_string(i);
            name+=suffix;
            auto status=fs::symlink_status(name,ec);
            if (status.type()==fs::file_type::not_found) {
                if (SaveCopy(name.c_str())) return name;
                return {};
            }
            if (ec) break;
        }
        error="Cannot find an available local replay name.";
        return {};
    }
    unsigned Beats() const { return stream.Beats(); }
    const std::string& LastError() const { return error.empty()?stream.LastError():error; }
    // The PC results action copies LastGame. A private run retains the
    // complete bytes after decoder shutdown, even without a file on disk.
    bool SaveCopy(const char* name) { return stream.SaveCopy(name); }
    bool Finish() { return !wanted || (started && stream.Finish()); }
};
} // namespace stockplay
