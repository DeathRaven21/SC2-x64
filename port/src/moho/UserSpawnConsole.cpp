#include "UserSpawnConsole.h"
#include "CameraList.h"
#include "GameRules.h"
#include "Localization.h"
#include "SharedRandom.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include "UserResearch.h"
#include "UserWorldInput.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
namespace {
std::string PropName(const ConsoleArgs& args) {
    return args.size()>1 ? gpg::STR_ToLower(args[1].c_str()) : "/props/rplaceholder/rplaceholder_prop";
}
}

UserSpawnConsole::UserSpawnConsole(Console& console,SimConsoleContext& view,
                                   const CameraList& cameras,SharedRandom* random)
    : mView(view),mCameras(cameras),mRandom(random),
      mUnit(console,"CreateUnit","spawn a unit by id at the mouse cursor or specified location, case sensitive",
            [this](const ConsoleArgs& args) { CreateUnit(args); }),
      mProps(console,"LotsOfProps","spawn 100 props all over the map 2nd Arg = name of prop",
             [this](const ConsoleArgs& args) { LotsOfProps(args); }),
      mProp(console,"CreateProp","Spawn a prop underneath the mouse cursor",
            [this](const ConsoleArgs& args) { CreateProp(args); }) {}

bool UserSpawnConsole::HasSession() const {
    if (mView.session) return true;
    ConsolePrint("%s",LOC(mView.lua,"<LOC _No_session>").c_str());
    return false;
}

void UserSpawnConsole::CreateUnit(const ConsoleArgs& args) {                   // 0xa31610
    if (!HasSession() || args.size()<2 || !mView.world) return;
    auto& orders=mView.world->Orders();
    auto position=mView.cursor;
    // Retail reads both coordinates when an X argument exists. Only
    // project complete pairs, to avoid reading past a truncated command.
    if (args.size()>=5) {
        const float x=float(std::atoi(args[3].c_str()));
        const float y=float(std::atoi(args[4].c_str()));
        if (x!=mScreenX || y!=mScreenY) {
            if (pick) position=pick(x,y);
            else if (auto* camera=mCameras.Find("WorldCamera"))
                position=camera->ScreenToWorld({x,y},true);
            else return;
            // Repeating the previous screen position uses the live world
            // cursor, even if that cursor moved between commands.
            mScreenX=x;
            mScreenY=y;
        }
    }
    const auto count=orders.player ? orders.player->armies.size() : orders.armies.size();
    unsigned index=mView.army;
    if (args.size()>=3) {
        index=unsigned(std::atoi(args[2].c_str()));
        if (index>=count) {
            ConsolePrint("Invalid army index (%d) -- must be less than %d",int(index),int(count));
            return;
        }
    } else if (int(index)<0 || index>=count) return;
    if (orders.player) {
        auto* army=orders.player->Army(index);
        if (!army) return;
        index=army->mConstant.mIndex;
    } else if (!orders.armies[index]) return;
    if (!orders.rules) return;
    const auto* unit=orders.rules->FindUnit(RResId(args[1].c_str()));
    if (!unit) {
        if (onUnknownUnit) onUnknownUnit();
        return;
    }
    auto* map=mView.world->Services().map;
    if (!map) return;
    auto p=unit->mFootprint.Snap(*map,{position.x,position.z});
    orders.driver.CreateUnit(index,RResId(unit->mBlueprintId.c_str()),{p.x,p.z},0.f);
}

void UserSpawnConsole::LotsOfProps(const ConsoleArgs& args) {                  // 0xa319f0
    if (!HasSession() || !mView.world) return;
    auto* map=mView.world->Services().map;
    if (!map) return;
    const auto name=PropName(args);
    const int count=args.size()>2 ? std::atoi(args[2].c_str()) : 100;
    if (count<=0) return;
    auto& random=mRandom ? *mRandom : SharedRandom::Get();
    auto& driver=mView.world->Orders().driver;
    for (int i=0;i<count;++i) {
        const float x=float(std::int16_t(random.Integer(map->Width())))+.5f;
        const float z=float(std::int16_t(random.Integer(map->Height())))+.5f;
        driver.CreateProp(name.c_str(),{x,map->SurfaceHeight(x,z),z});
    }
}

void UserSpawnConsole::CreateProp(const ConsoleArgs& args) {                   // 0xa31c80
    if (!HasSession()) return;
    if (auto* driver=dynamic_cast<CSimDriver*>(mView.session))
        driver->CreateProp(PropName(args).c_str(),mView.cursor);
}
} // namespace Moho
