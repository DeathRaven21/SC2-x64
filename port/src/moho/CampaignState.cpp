#include "CampaignState.h"
#include "CommandLine.h"
#include "Disk.h"
#include "LuaTable.h"
#include <algorithm>
#include <cstdlib>

namespace Moho {
CampaignState::CampaignState(const CommandLine& args) {
    unlock=args.Find("/unlock_campaigns");
}

LuaObject CampaignState::Field(const char* key,bool gamepad) const {
    return LuaRawField(LuaRawField(info,key),gamepad?"gamepad":"pc");
}

const char* CampaignState::Sound(const std::string& key) const {
    const auto found=sounds.find(key);
    return found==sounds.end()?nullptr:found->second.c_str();
}

int CampaignState::LastOperation() const {
    std::string prefix="SC2_CA_";
    if (faction=="UEF") prefix+="U";
    else if (faction=="Illuminate") prefix+="I";
    else if (faction=="Cybran") prefix+="C";
    else if (faction=="Tutorial") prefix+="TUT_";
    int last=0;
    for (const auto& id:completed) {
        const auto pos=id.find(prefix);
        if (pos==std::string::npos) continue;
        // The search accepts a match inside the ID, but the original substring
        // starts at prefix.size() even if pos is nonzero.
        const auto number=id.substr(prefix.size(),id.size()-pos);
        const int value=std::atoi(number.c_str());
        if (value>0) last=std::max(last,value-1);
    }
    return last;
}

int CampaignState::Next() {
    index=index==LastOperation()?0:int(unsigned(index)+1);
    return index;
}
int CampaignState::Previous() {
    index=index?int(unsigned(index)-1):LastOperation();
    return index;
}
int CampaignState::CycleDifficulty() {
    switch (difficulty) {
    case 1:difficulty=2;break;
    case 2:difficulty=3;break;
    case 3:difficulty=1;break;
    }
    return difficulty;
}

namespace {
const char* MoviePath(const std::string& faction) {
    const char* movie=nullptr;
    if (faction=="UEF") movie="/movies/UEF_load.usm";
    else if (faction=="Cybran") movie="/movies/cybran_load.usm";
    else if (faction=="Illuminate") movie="/movies/illuminate_load.usm";
    return movie;
}
} // namespace

bool CampaignState::Preloading() const {
    return preload && bool(std::atomic_load(&preload->task));
}

void CampaignState::QueueMovie(const std::function<void(CBackgroundTask&)>& start) {
    auto token=std::make_shared<PendingMovie>();
    std::weak_ptr<PendingMovie> owner=token;
    auto work=[owner,path=MoviePath(faction)](CBackgroundTaskControl&) {
        if (path) {
            DISK_Preload(path);
            if (auto slot=owner.lock())
                std::atomic_store(&slot->task,std::shared_ptr<CBackgroundTask>{});
        }
        return true;
    };
    auto task=std::make_shared<CBackgroundTask>("Preload Movies",std::move(work));
    token->task=task;
    preload=std::move(token);
    if (start) start(*task);
    else task->Start();
}

bool CampaignState::PreloadMovie(void (*load)(const char*)) {
    if (auto* movie=MoviePath(faction)) {
        (load?load:DISK_Preload)(movie);
        preload.reset();
    }
    return true;
}
} // namespace Moho
