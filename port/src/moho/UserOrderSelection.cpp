#include "UserWorldView.h"
#include "UserSelectionInsert.h"
#include "BoundsReflect.h"
#include "CommandPath.h"
#include "ArmyVariableData.h"
#include "STIMap.h"
#include "SpatialTree.h"
#include "gpg/RectOps.h"
#include "NavigationGoal.h"
#include "UnitBlueprint.h"
#include "WeaponBlueprint.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

UserUnit* QueuedUnit(const ScopedWeakPtr<UserEntity>& ref) {
    auto* unit=dynamic_cast<UserUnit*>(ref.Get());
    return unit && !unit->mDead && unit->mQueue ? unit : nullptr;
}

bool Mobile(const UserUnit& unit) {
    unsigned movement=unsigned(unit.mUnitVariable.mMovement);
    return movement>=1 && movement<=9;
}

int Coordinate(float v) {
    return v>=-0x1p31f && v<0x1p31f ? int(v) : std::numeric_limits<int>::min();
}

SOCellPos Cursor(Vec v) {
    return {std::int16_t(Coordinate(v.x)),std::int16_t(Coordinate(v.z))};
}

bool Reaches(const PathGrids* grids,const UserUnit& unit,SOCellPos point) {
    if (!Mobile(unit)) return true;
    auto path=unit.mUnitVariable.mPathMove;
    return path!=PMT_Invalid && PathConnected(grids,path,Cursor(unit.mPosition),point);
}

void Sum(Vec& total,Vec position) {
    total.x+=position.x;
    total.y+=position.y;
    total.z+=position.z;
}

void Average(Vec& total,unsigned count) {
    if (!count) return;
    float inverse=1.f/float(count);
    total.x*=inverse;total.y*=inverse;total.z*=inverse;
}

Vec Destination(const UserCommand& cmd,const UserOrderContext& orders) {       // 0x9ee4d0
    return cmd.Target(orders.entities).Position();
}
} // namespace

bool UserFootprintClear(const STIMap& map,const SpatialTree& scene,
                        const SFootprint& footprint,SOCellPos cell) {
    const auto site=footprint.Bounds(cell);
    if (site.x0<0 || site.y0<0 || site.x1>=map.Width() || site.y1>=map.Height()) return false;
    // This check uses the entire unit layer and raw footprint cells. A
    // shared edge is allowed and moving blueprints never block this query.
    gpg::fastvector_n<void*,100> objects;
    scene.Query(0x100,objects);
    for (void* object:objects) {
        auto* entity=static_cast<UserEntity*>(object);
        auto* unit=entity ? entity->ToUserUnit() : nullptr;
        if (!unit || !unit->mBlueprint || unit->mBlueprint->Query10() || !(unit->mFlags698&8))
            continue;
        const auto& fp=unit->mBlueprint->mFootprint;
        const auto other=fp.Bounds(FootprintCell(fp,unit->mPosition));
        if (std::max(site.x0,other.x0)<std::min(site.x1,other.x1) &&
            std::max(site.y0,other.y0)<std::min(site.y1,other.y1)) return false;
    }
    return true;
}

bool UserWorldView::WithinBuildRange(const STIMap& map,const RUnitBlueprint& bp,
                                    SCoordsVec2 point) const {
    auto selected=mOrders.Selected();
    if (selected.empty()) return false;
    auto center=bp.mFootprint.Snap(map,point);
    for (auto& entry:selected) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        auto* builder=unit && unit->mBlueprint?unit->mBlueprint->AsUnit():nullptr;
        if (!builder) continue;
        float limit=builder->mEconomy.mMaxBuildDistance;
        if (limit>0) {
            float dx=unit->mPosition.x-center.x,dz=unit->mPosition.z-center.z;
            if (std::sqrt(dx*dx+dz*dz)>limit) return false;
        }
    }
    return true;
}

bool UserWorldView::CanBuild(const WorldOrderServices& services,const RUnitBlueprint& bp,
                             SCoordsVec2 point,BuildSite& site,const UserCommand* ignore) const {
    if (!services.map || !services.resources) return false;
    auto current=mOrders.view.army;
    auto* army=current<mOrders.armies.size()?mOrders.armies[current]:nullptr;
    bool allowWater=bp.mPhysics.mCanIgnoreWaterBuildCap && army && army->mUnknown10D;
    if (!services.map->CanBuild(bp,bp.mFootprint,point,*services.resources,
                                site,allowWater,services.options)) return false;
    auto bounds=bp.SkirtBounds({site.position.x,site.position.z});
    bool water=allowWater || (bp.mPhysics.mBuildOnLayerCaps&LAYER_Water);
    if (bp.mPhysics.mBuildRestriction!=RULEUBR_OnMassDeposit &&
        !PathClearForBuild(mOrders.paths,services.waterChecks,
                           {Coordinate(bounds.x0),Coordinate(bounds.y0),
                            Coordinate(bounds.x1),Coordinate(bounds.y1)},water)) return false;
    auto& area=services.map->PlayableArea();
    if (!(area.x0+2<bounds.x0 && area.y0+2<bounds.y0 &&
          bounds.x1<area.x1-2 && bounds.y1<area.y1-2)) return false;

    constexpr auto height=std::numeric_limits<float>::max();
    gpg::AxisAlignedBox box{{bounds.x0-8,-height,bounds.y0-8},
                            {bounds.x1+8,height,bounds.y1+8}};
    auto overlaps=[&](const UserUnit* unit) {
        if (!unit || !(unit->mFlags698&8) || !unit->mBlueprint) return false;
        auto* existing=unit->mBlueprint->AsUnit();
        if (!existing || (existing->Query10() && !unit->mBeingBuilt)) return false;
        auto pos=unit->mPosition;                                              // 0xa88200
        return gpg::Overlaps(bounds,existing->SkirtBounds({pos.x,pos.z}));
    };
    if (services.queryUnits) {
        for (auto* unit:services.queryUnits(box,0x100)) if (overlaps(unit)) return false;
    } else {
        // Local views can have a lookup table before their spatial index exists.
        for (auto& entry:mOrders.entities) {
            auto* unit=dynamic_cast<UserUnit*>(entry.second);
            if (!unit) continue;
            auto p=unit->mPosition;
            if (p.x>=box.low.x && p.x<=box.high.x && p.z>=box.low.z && p.z<=box.high.z &&
                overlaps(unit)) return false;
        }
    }
    for (auto& entry:mOrders.commands.mCommands) {
        auto& cmd=entry.second;
        if (&cmd==ignore || cmd.Type()!=UNITCOMMAND_BuildMobile) continue;
        auto* plan=cmd.mConstant.mBlueprint;
        auto* type=plan?plan->AsUnit():nullptr;
        if (!type) continue;
        auto pos=Destination(cmd,mOrders);
        if (gpg::Overlaps(bounds,type->SkirtBounds({pos.x,pos.z}))) return false;
    }
    return true;
}

void UserWorldView::SplitRally(const UserSelection& input,UserSelection& rally,
                               UserSelection& other) const {                 // 0xc1da90
    for (auto& entry:input)
        if (auto* unit=dynamic_cast<UserUnit*>(entry.second.Get()))
            (unit->HasCategory(mOrders.rules,"RALLYPOINT")?rally:other).try_emplace(unit,unit);
}

void UserWorldView::FilterConnected(UserSelection& selection) const {
    auto point=Cursor(mOrders.view.cursor);
    for (auto it=selection.begin();it!=selection.end();) {
        auto* unit=dynamic_cast<UserUnit*>(it->second.Get());
        if (unit && !Reaches(mOrders.paths,*unit,point)) it=selection.erase(it);
        else ++it;
    }
}

bool UserWorldView::CanMove() {
    if (!mCheckPath) return true;
    auto point=Cursor(mOrders.view.cursor);
    if (mCacheValid && point.x==mCachedCursor.x && point.z==mCachedCursor.z)
        return mCachedResult;
    mCachedCursor=point;
    mCacheValid=true;
    auto input=mOrders.Selected();
    // 0xc2885a accepts an empty selection on a miss but leaves the cached
    // byte at zero. A repeat in that same cell therefore returns false.
    mCachedResult=!input.empty();
    if (input.empty()) return true;
    for (auto& entry:input) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (unit && !Reaches(mOrders.paths,*unit,point)) {
            mCachedResult=false;
            break;
        }
    }
    return mCachedResult;
}

bool UserWorldView::HasTeleportation(const UserSelection& input) const {        // 0xc1d240
    for (auto& entry:input) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (unit && unit->HasCategory(mOrders.rules,"TELEPORTATION")) return true;
    }
    return false;
}

void UserWorldView::SplitTransport(const UserSelection& input,UserSelection& air,
                                   UserSelection& land) const {              // 0xc1dcd0
    for (auto& entry:input) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit || !Mobile(*unit)) continue;
        if (unit->HasCategory(mOrders.rules,"TRANSPORTATION") &&
            unit->HasCategory(mOrders.rules,"AIR") &&
            !unit->HasCategory(mOrders.rules,"AIRSTAGINGPLATFORM"))
            air.try_emplace(unit,unit);
        else if (unit->HasCategory(mOrders.rules,"LAND")) land.try_emplace(unit,unit);
    }
}

void UserWorldView::SplitRebuilders(const UserSelection& input,UserSelection& other,
                                    UserSelection& rebuilders) const {       // 0xc1dfe0
    for (auto& entry:input)
        if (auto* unit=dynamic_cast<UserUnit*>(entry.second.Get()))
            InsertUserSelection(unit->HasCategory(mOrders.rules,"REBUILDER")?rebuilders:other,unit,unit);
}

void UserWorldView::SplitFireState(const UserSelection& input,UserSelection& mobile,
                                   UserSelection& other) const {             // 0xc1e120
    for (auto& entry:input) {
        if (auto* unit=dynamic_cast<UserUnit*>(entry.second.Get())) {
            bool group=Mobile(*unit) && !unit->mUnitVariable.mAttributes.mFireState;
            (group?mobile:other).try_emplace(unit,unit);
        }
    }
}

bool UserWorldView::CanAttack(const UserUnit& unit,const UserEntity* target,bool checkRange) const {
    const bool mobile=Mobile(unit);
    const auto& variable=unit.mUnitVariable;
    const auto* bp=unit.mBlueprint?unit.mBlueprint->AsUnit():nullptr;
    auto pathAllowed=[&](Vec point,bool entity) {
        if (!bp) return false;
        for (auto* weapon:bp->mResolvedWeapons) {
            if (!weapon || weapon->mTargetPathType==PMT_Count) continue;
            if (entity && target->HasCategory(mOrders.rules,"STRUCTURE")) return false;
            if (!PathAllowed(mOrders.paths,Coordinate(point.x),Coordinate(point.z),
                             weapon->mTargetPathType,0xfe)) return false;
        }
        return true;
    };
    auto distance=[&](Vec point) {
        float dx=point.x-unit.mPosition.x,dz=point.z-unit.mPosition.z;
        return std::sqrt(dz*dz+dx*dx);
    };
    if (!target || !target->mBlueprint) {
        if (!checkRange) return false;
        if (mobile) return true;
        auto point=mOrders.view.cursor;
        if (!pathAllowed(point,false)) return false;
        auto range=distance(point);
        // A ground click uses open endpoints, even for disabled weapons.
        for (const auto& w:variable.mWeapons)
            if (range>w.mUnknown120 && range<w.mUnknown124) return true;
        return false;
    }
    if (target->HasFlag(1)) return false;
    const auto layer=target->mLayer;
    if (mobile) {
        if (variable.mFlags68[1]) {
            if (layer==LAYER_Air && unit.HasCategory(mOrders.rules,"OVERLAYANTIAIR")) return true;
            if (layer==LAYER_Land && unit.HasCategory(mOrders.rules,"OVERLAYDIRECTFIRE")) return true;
        }
        if (unit.mLayer==LAYER_Land && (layer==LAYER_Sub || layer==LAYER_Seabed) &&
            (variable.mMovement==RULEUMT_Amphibious || variable.mMovement==RULEUMT_AmphibiousFloating)
            && unit.HasCategory(mOrders.rules,"OVERLAYANTINAVY")) return true;
        if (unit.mLayer==LAYER_Seabed && layer==LAYER_Land &&
            variable.mMovement==RULEUMT_Amphibious &&
            unit.HasCategory(mOrders.rules,"OVERLAYDIRECTFIRE")) return true;
    }
    if (!pathAllowed(target->mPosition,true)) return false;
    auto range=checkRange?distance(target->mPosition):0.f;
    auto ordinal=unsigned(target->mBlueprint->mBlueprintOrdinal);
    for (const auto& w:variable.mWeapons) {
        if (!w.mUnknown12C || !(w.mLayer&layer)) continue;
        if (unsigned(layer)-1<31u) {
            unsigned index=0;
            for (unsigned n=unsigned(layer);n>1;n>>=1) ++index;
            if (w.mTargetRestrictByLayer[index].mSet.Contains(ordinal)) continue;
        }
        if (w.mUnknown00.mSet.Contains(ordinal)) continue;
        if (!w.mUnknown28.empty() && !w.mUnknown28.mSet.Contains(ordinal)) continue;
        if (mobile || !checkRange || (w.mUnknown120<=range && range<=w.mUnknown124)) return true;
    }
    return false;
}

bool UserWorldView::HasAttacker(const UserEntity* target) const {
    if (!target || target->mDead) return false;
    for (auto& item:mOrders.view.selected) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (unit && CanAttack(*unit,target,true)) return true;
    }
    return false;
}

bool UserWorldView::CanBoard(const UserEntity* target) const {
    if (!target || target->mDead || target->mBeingBuilt || target->mLayer==LAYER_Seabed) return false;
    auto has=[&](const char* name) { return target->HasCategory(mOrders.rules,name); };
    bool teleporter=has("TELEPORTATION"),transport=has("TRANSPORTATION"),beacon=has("FERRYBEACON");
    auto* carrier=dynamic_cast<const UserUnit*>(target);
    for (auto& item:mOrders.view.selected) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit || unit->mDead || unit->mBeingBuilt || !unit->mBlueprint) continue;
        auto* bp=unit->mBlueprint->AsUnit();
        if (!bp) continue;
        auto path=unit->mUnitVariable.mPathMove;
        if (path<PMT_Count && !PathConnected(mOrders.paths,path,Cursor(unit->mPosition),
                                             Cursor(target->mPosition))) continue;
        if (!beacon && !has("CANTRANSPORTCOMMANDER") && unit->HasCategory(mOrders.rules,"COMMAND"))
            continue;
        if (transport && carrier && unit->HasCategory(mOrders.rules,"EXPERIMENTAL")) {
            auto* vehicle=carrier->mBlueprint?carrier->mBlueprint->AsUnit():nullptr;
            if (vehicle && vehicle->mTransport.mStorageSlots<bp->mTransport.mStorageSize) continue;
        }
        if (teleporter && !beacon && carrier && !carrier->HasFlag(2)) continue;
        if (transport || teleporter || beacon) {
            if (!bp->mAir.mCanFly) return true;
        } else if (has("AIRSTAGINGPLATFORM")) {
            if (bp->mAir.mCanFly && !unit->HasCategory(mOrders.rules,"CANNOTUSEAIRSTAGING"))
                return true;
        } else if (has("PODSTAGINGPLATFORM") && unit->HasCategory(mOrders.rules,"POD")) return true;
    }
    return false;
}

bool UserWorldView::CanPickUp(const UserEntity* target) const {
    auto* unit=dynamic_cast<const UserUnit*>(target);
    if (!unit || unit->mDead || unit->mBeingBuilt || !unit->mBlueprint) return false;
    auto* bp=unit->mBlueprint->AsUnit();
    if (!bp || unit->HasCategory(mOrders.rules,"EXPERIMENTAL")) return false;
    for (auto& item:mOrders.view.selected) {
        auto* vehicle=item.second.Get();
        if (!vehicle || vehicle->mLayer==LAYER_Seabed) continue;
        auto has=[&](const char* name) { return vehicle->HasCategory(mOrders.rules,name); };
        if (has("TELEPORTATION") || !has("TRANSPORTFOCUS")) continue;
        if (!has("CANTRANSPORTCOMMANDER") && unit->HasCategory(mOrders.rules,"COMMAND")) continue;
        if (has("TRANSPORTATION") || has("FERRYBEACON")) {
            if (!bp->mAir.mCanFly) return true;
        } else if (has("AIRSTAGINGPLATFORM") && bp->mAir.mCanFly) return true;
    }
    return false;
}

bool UserWorldView::AllFactories() const {
    for (auto& item:mOrders.view.selected) {
        auto* entity=item.second.Get();
        if (!entity || !entity->HasCategory(mOrders.rules,"FACTORY")) return false;
    }
    return true;
}

bool UserWorldView::OnlyTarget(const UserEntity* target) const {
    for (auto& item:mOrders.view.selected) if (item.second.Get()!=target) return false;
    return true;
}

bool UserWorldView::CanJoinAttack(unsigned commandId) const {
    auto* cmd=mOrders.commands.Find(commandId);
    if (!cmd || (cmd->Type()!=UNITCOMMAND_Attack && cmd->Type()!=UNITCOMMAND_FormAttack))
        return false;
    for (auto& entry:mOrders.view.selected)
        if (auto* unit=QueuedUnit(entry.second))
            if (unit->mQueue->Contains(cmd)) return false;
    return true;
}

UserCommand* UserWorldView::OrderAt(const UserSelection& input,Vec position,
                                    const REntityBlueprint& blueprint) const {
    if (input.size()!=1) return nullptr;
    auto* unit=QueuedUnit(input.begin()->second);
    if (!unit) return nullptr;
    auto point=FootprintCell(blueprint.mFootprint,position);
    for (auto& link:unit->mQueue->Commands()) {
        auto* cmd=link.Get();
        if (cmd && cmd->mConstant.mBlueprint==&blueprint) {
            auto cell=FootprintCell(blueprint.mFootprint,Destination(*cmd,mOrders));
            if (point.x==cell.x && point.z==cell.z) return cmd;                 // 0x666750
        }
    }
    return nullptr;
}

bool UserWorldView::CanPatrol(const UserSelection& selected,UserCommand* cmd) const {
    if (!cmd || selected.empty()) return false;
    auto type=cmd->Type();
    if (type!=UNITCOMMAND_Move && type!=UNITCOMMAND_FormMove) return false;
    for (auto& entry:selected) {
        auto* unit=QueuedUnit(entry.second);
        if (!unit) continue;
        auto& q=*unit->mQueue;
        auto& commands=q.Commands();
        if (commands.size()<2 || commands[commands.size()-1].Get()==cmd || !q.Contains(cmd))
            return false;
        for (auto& link:commands)
            if (!link.Get() || link.Get()->Type()!=type) return false;
    }
    return true;
}

void UserWorldView::ConvertToPatrol(const UserSelection& selected,UserCommand& first) {
    const auto previous=first.Type();
    auto next=previous==UNITCOMMAND_Move?UNITCOMMAND_Patrol:UNITCOMMAND_FormPatrol;
    // The original carries this flag from one unit's queue into the next.
    bool found=false;
    for (auto& entry:selected) {
        if (auto* unit=QueuedUnit(entry.second)) {
            for (auto& link:unit->mQueue->Commands()) {
                auto* command=link.Get();
                if (!command) continue;
                if (command==&first) found=true;
                if (found && command->Type()==previous) mOrders.SetType(*command,next);
            }
        }
    }
}

bool UserWorldView::PatrolStart(const UserSelection& input,Vec& start,bool clear) const { // 0xc1d4d0
    unsigned count=0;
    Vec last{},zero{};
    for (auto& entry:input) {
        auto* unit=QueuedUnit(entry.second);
        if (!unit) continue;
        ++count;
        Sum(start,unit->mPosition);
        if (clear) continue;
        auto& queue=!Mobile(*unit) && unit->mFactoryQueue ? unit->mFactoryQueue : unit->mQueue;
        if (auto* command=queue->Last()) {
            auto type=command->Type();
            if (type==UNITCOMMAND_Patrol || type==UNITCOMMAND_FormPatrol) return true;
            Vec position=Destination(*command,mOrders);
            if (std::memcmp(&position,&InvalidVector3f(),sizeof(position))) last=position;
        }
    }
    if (std::memcmp(&last,&zero,sizeof(last))) start=last;
    else Average(start,count);
    return false;
}

bool UserWorldView::FerryStart(const UserSelection& input,Vec& start) const {    // 0xc1d760
    bool continuing=true;
    unsigned count=0;
    for (auto& entry:input) {
        auto* unit=QueuedUnit(entry.second);
        if (!unit) continue;
        ++count;
        auto* command=unit->mQueue->Last();
        Sum(start,command?Destination(*command,mOrders):unit->mPosition);
        if (!command || command->Type()!=UNITCOMMAND_Ferry) continuing=false;
    }
    Average(start,count);
    return continuing;
}
} // namespace Moho
