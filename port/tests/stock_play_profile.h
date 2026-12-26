#pragma once
#include "../src/moho/UserPrefsStore.h"
#include <cstdio>
#include <filesystem>
#include <exception>

namespace stockplay {
// The native store adds the original publisher, game and Game.prefs path.
// Give the preview its own local root, away from the installed player.
// MenuFiles mounts the game before Open can run a preferences script.
class MenuPreferences {
public:
    MenuPreferences(const std::filesystem::path& gameData,bool persistent)
        :enabled(persistent),root(std::filesystem::current_path()/"x64-profile"),
         files(root.wstring(),(gameData.parent_path()/"bin").u8string()),store(files) {}

    ~MenuPreferences() {
        // GameApplicationLifecycle::Shutdown saves file-backed preferences
        // after the frontend closes. Leaving the lobby can update the profile
        // without a pending frame save. Do not publish a failed startup.
        auto* prefs=store.Current();
        if (!enabled || !prefs || !prefs->HasFile() || std::uncaught_exceptions()) return;
        try {
            prefs->Save();
        } catch (const std::exception& e) {
            std::fprintf(stderr,"Could not save the local Game.prefs on exit: %s\n",e.what());
        }
    }

    Moho::CUserPrefs& Open() {
        if (!enabled || store.Current()) return store.Get();
        std::error_code error;
        std::filesystem::create_directory(root,error);
        if (error) {
            std::fputs("Cannot create x64-profile. Using temporary settings.\n",stderr);
            return store.Get();
        }
        if (!store.Load())
            std::fputs("Invalid local Game.prefs. Loading defaults.\n",stderr);
        auto& prefs=store.Get();
        prefs.save=[this](const Moho::CUserPrefs&) {
            if (!store.Save()) std::fputs("Could not save the local Game.prefs.\n",stderr);
        };
        return prefs;
    }

    // SavePreferences requests a write at the next frame. A transition or
    // a close event may finish the scene before another frame is drawn.
    static void Flush(Moho::CUserPrefs& prefs) {
        if (prefs.HasFile() && prefs.SavePending()) prefs.Flush();
    }
    void Flush() {
        if (auto* prefs=store.Current()) Flush(*prefs);
    }

private:
    const bool enabled;
    const std::filesystem::path root;
    Moho::WindowsUserPrefsFiles files;
    Moho::UserPrefsStore store;
};
} // namespace stockplay
