#include "PlacementCache.h"
#include "CommandGhost.h"
#include "GameRules.h"
#include "MeshInstance.h"
#include "ShaderPrograms.h"
#include "STIMap.h"
#include "ScmFactory.h"
#include "UIBuildDragger.h"
#include "UnitBlueprint.h"

namespace Moho::draw {
namespace {
using Model=std::shared_ptr<MeshInstance>;

Model CreateModel(UserOrderContext& orders,CommandGhostResources& r,unsigned tick,
                  const RUnitBlueprint& bp,bool queued) {
    auto* mesh=orders.rules?orders.rules->FindMesh(bp.mDisplay.mMeshBlueprint):nullptr;
    if (!mesh) return {};
    MeshMaterialPtr material;
    if (queued) {
        if (mesh->mLODs.empty()) return {};
        const auto& sets=mesh->mLODs.front().mMaterialSets;
        if (sets.empty() || sets.front().mMaterials.empty()) return {};
        material=std::make_shared<MeshMaterial>();
        material->Prepare(CommandGhostStyle(*mesh),r.textures,r.shaders);
    }
    float scale=bp.mDisplay.mUniformScale;
    return r.meshes.Create(r.host,tick,queued?0xd800d800u:0xff00ff00u,~0u,mesh,
                           {scale,scale,scale},false,std::move(material));
}

bool InProgress(UserCommand& command,const UserEntityMap& entities) {
    for (auto& item:command.Members(entities)) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit || !(unit->mUnitVariable.mUnknown2C[3]>0) ||
            !unit->HasState(UNITSTATE_Building) || !unit->mQueue) continue;
        auto* front=unit->mQueue->First();
        if (front && front->mConstant.mId==command.mConstant.mId) return true;
    }
    return false;
}
} // namespace

void PlacementCache::Clear() {
    models.Clear();
    types.clear();
}

void PlacementCache::Append(CommandGhostResources& r,unsigned tick,const RUnitBlueprint& bp) {
    models.Append(CreateModel(orders,r,tick,bp,false));
    InsertPlacementTypes(types,types.size(),1,&bp);
}

void PlacementCache::Replace(CommandGhostResources& r,unsigned tick,std::size_t i,
                             const RUnitBlueprint& bp) {
    models.items[i]=CreateModel(orders,r,tick,bp,false);
    types[i]=&bp;
}

void PlacementCache::UpdateQueued(CommandGhostResources& r,unsigned tick) {
    PlacementQueue<MeshInstance> next;
    for (auto& pair:orders.commands.mCommands) {
        auto& command=pair.second;
        if (command.Type()!=UNITCOMMAND_BuildMobile || InProgress(command,orders.entities)) continue;
        auto id=unsigned(command.mConstant.mId);
        auto found=queued.Find(id);
        Model actor;
        if (found!=queued.entries.end()) {
            actor=found->second;
            actor->model.body->shown=true;                                    // 0xa52896
        } else {
            auto* type=command.mConstant.mBlueprint;
            auto* unit=type?type->AsUnit():nullptr;
            if (!unit) continue;
            actor=CreateModel(orders,r,tick,*unit,true);
            if (!actor) continue;
        }
        next.Insert(id,actor);
        PlaceCommandGhost(*actor,command.Target(orders.entities).Position(),tick);
    }
    queued.Swap(next);
}

void PlacementCache::SetGraphOpen(bool open) {                                // 0xa53491
    if (graphOpen==open) return;
    graphOpen=open;
    for (auto& item:queued.entries) item.second->model.body->shown=!open;
}

bool PlacementCache::Begin(const WorldOrderEvent& event,CommandGhostResources& r,unsigned tick) {
    auto* bp=event.blueprint?event.blueprint->AsUnit():nullptr;
    auto* next=bp && orders.rules?orders.rules->FindMesh(bp->mDisplay.mMeshBlueprint):nullptr;
    state=PlacementState::Valid;
    const bool change=mesh!=next || mode!=event.kind;
    if (change) Clear();
    mesh=next;
    mode=event.kind;
    UpdateQueued(r,tick);
    if (change) {
        pending.Reset();
        retained.Clear();
    }
    waiting=true;
    if ((mode!=WorldOrderEvent::Place && mode!=WorldOrderEvent::Build) ||
        !mesh || mesh->mLODs.empty()) return false;
    auto& handles=pending.mHandles;
    if (handles.empty()) {
        handles.reserve(SimVectorCount<8>(mesh->mLODs.size()));
        for (auto& level:mesh->mLODs)
            if (!level.mMeshName.empty())
                handles.push_back({r.host.Request(level.mMeshName.c_str(),gpg::RTYPE_Of<RScmResource>())});
    }
    return true;
}

bool PlacementCache::Fetch(ResourceFactoryHost& host) {
    if (!mesh) return false;
    for (const auto& h:pending.mHandles) if (!h.IsReady()) return false;
    if (retained.items.empty()) {
        retained.Reserve(mesh->mLODs.size());
        for (auto& level:mesh->mLODs) {
            if (level.mMeshName.empty()) continue;
            auto model=GetScmResource(host,level.mMeshName.c_str());
            if (model) retained.Append(model);
        }
    }
    return true;
}

void PlacementCache::Place(const WorldOrderEvent& event,const UIBuildDragger& drag,
                           BuildPreview& preview,CommandGhostResources& r,unsigned tick,
                           bool templated,std::vector<BuildGhost>& out) {
    start=drag.mStart;
    end=drag.mEnd;
    out.clear();
    if (HasCoordinates(start)?!HasCoordinates(end):!HasCoordinates(event.position)) return;
    waiting=false;
    preview.Collect(event,drag,out);
    for (std::size_t i=0;i<out.size();++i) {
        const auto& ghost=out[i];
        auto& bp=*ghost.blueprint;
        state=ghost.state;
        if (i>=models.items.size()) Append(r,tick,bp);
        else if (templated) Replace(r,tick,i,bp);                              // 0xa52001
        else if (types[i]) types[i]=&bp;
        if (auto& instance=models.items[i]) {
            auto& body=*instance->model.body;
            bool illuminate=bp.mGeneral.mFactionName=="Illuminate";
            body.primaryColor=illuminate?ghost.color:0xff222222u;
            body.secondaryColor=illuminate?0xff222222u:ghost.color;
            PlaceCommandGhost(*instance,ghost.position,tick);
        }
    }
    if (models.items.size()>out.size()) {
        models.Resize(out.size());
        types.resize(out.size());
    }
}
} // namespace Moho::draw
