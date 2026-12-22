#pragma once
#include "BackgroundTask.h"
#include "LuaObject.h"
#include <map>
#include <set>
#include <string>

namespace Moho {
class CommandLine;
namespace ui { class Scene; }

// The script state and scene manager outlive the menu. Scene objects are
// owned by that manager, independently of the selected campaign.
struct CampaignState {
    static inline bool unlock=false;                                            // 0x18cad49
    explicit CampaignState(const CommandLine&);                                 // 0xc2b7a0
    ~CampaignState()=default;                                                  // 0xc2b8a0

    ui::Scene* menu=nullptr;
    ui::Scene* selection=nullptr;
    std::string faction,operation;
    int index=0;                                                              // +0x40
    LuaObject info;                                                           // +0x44
    int operationsPerFaction=0;
    std::set<std::string> completed;                                           // +0x5c
    int difficulty=2;                                                         // +0x68
    std::map<std::string,std::string> sounds;
    bool initialized=false,skipNIS=false;
    // A worker can outlive the menu after cancellation. Each launch gets
    // its own token so an old completion cannot clear a replacement.
    struct PendingMovie { std::shared_ptr<CBackgroundTask> task; };
    std::shared_ptr<PendingMovie> preload;
    bool Preloading() const;
    void QueueMovie(const std::function<void(CBackgroundTask&)>& start={});

    LuaObject Field(const char* key,bool gamepad) const;                       // 0xc2c350
    const char* Sound(const std::string& key) const;                            // 0xc31010
    int LastOperation() const;                                                 // 0xc30b40
    int Next();                                                               // 0xc2c560
    int Previous();                                                           // 0xc2c5a0
    int CycleDifficulty();                                                     // 0xc30fb0
    bool PreloadMovie(void (*load)(const char*)=nullptr);                      // 0xc2c5e0
};
} // namespace Moho
