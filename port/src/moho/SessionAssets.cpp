#include "SessionAssets.h"
#include "LuaCallObserver.h"
#include "AnimBlueprint.h"
#include "BatchFactory.h"
#include "BatchTexture.h"
#include "D3DTextureResource.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "MeshBlueprint.h"
#include "ResourceManager.h"
#include "ScaResource.h"
#include "ScmFactory.h"
#include "ScmResource.h"
#include "Sim.h"
#include "SimSession.h"
#include "SimVectorCount.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <thread>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Names=std::vector<std::string>;

LuaObject List(lua_State* L,const char* name) {
    lua_getglobal(L,name);
    const int status=LuaCallback(L,0,1,name);
    LuaObject result;
    if (!status && lua_istable(L,-1)) result=LuaObject(L,-1);
    lua_pop(L,1);
    return result;
}

std::string Name(const LuaObject& item) {
    if (!item.State()) return {};
    auto* value=item.PushArgument().ToString();
    std::string name=value ? value:"";
    lua_pop(item.State(),1);
    return name;
}

void UnitFiles(Sim& sim,const std::string& name,Names& meshes,Names& textures,Names& animations) {
    auto& rules=*sim.mRules;                                                   // 0x874760
    auto* unit=rules.FindUnit(RResId(name.c_str()));
    if (!unit) return;
    if (auto* mesh=rules.FindMesh(unit->mDisplay.mMeshBlueprint)) {
        for (const auto& lod:mesh->mLODs) {
            if (lod.mMeshName.empty()) continue;
            meshes.push_back(lod.mMeshName);
            for (const auto& set:lod.mMaterialSets)
                for (const auto& m:set.mMaterials)
                    for (auto* file:{&m.mDiffuseName,&m.mNormalName,&m.mMaskName,&m.mTeamName,
                                     &m.mRampName,&m.mDamageName,&m.mDetailName,&m.mEffectName})
                        if (!file->empty()) textures.push_back(*file);
        }
    }
    auto set=LuaRawField(unit->GetLuaObject(sim.mLua),"AnimSet");
    if (!LuaIsTable(set)) return;
    for (LuaTableIterator it(set);it;++it) {
        if (it.Value().Type()!=LUA_TSTRING) continue;
        auto id=RResId(Name(it.Value()).c_str());
        if (auto* raw=rules.FindRawAnim(id)) {
            animations.push_back(raw->mScaName);
        } else if (auto* pack=rules.FindAnimPack(id)) {
            for (auto& entry:pack->mRawAnimEntries)
                if (entry.mRawAnim) animations.push_back(entry.mRawAnim->mScaName);
        }
    }
}

struct Group {
    const char* key;
    gpg::RType* (*type)();
    Names names{};
};
template<class T> gpg::RType* Type() { return gpg::RTYPE_Of<T>(); }

void Request(Group* groups,unsigned count,CPrefetchSet& set,const SimSessionOptions& host) {
    std::size_t total=0;
    for (unsigned i=0;i<count;++i) {
        auto& names=groups[i].names;
        std::sort(names.begin(),names.end());
        total+=names.size();
    }
    set.mHandles.reserve(total);
    for (unsigned i=0;i<count;++i) {
        if (groups[i].names.empty()) continue;
        auto& manager=host.resources ? *host.resources:ResourceManager::Get();
        auto* type=groups[i].type();
        if (!type) throw std::logic_error("simulation resource type missing");
        for (auto& name:groups[i].names)
            set.mHandles.push_back({manager.Request(name.c_str(),type)});
    }
}
} // namespace

bool SessionAssets::IsReady() const {
    for (auto& handle:mPending.mHandles) if (!handle.IsReady()) return false;
    return true;
}

void SessionAssets::Preload(Sim& sim,const SimSessionOptions& host) {
    // A standalone launch does not pass through renderer initialization.
    // Prefetch tables still name all four resource classes in that case.
    SCM_RegisterReflection();
    SCA_RegisterReflection();
    BATCHTEXTURE_RegisterReflection();
    RegisterD3DTextureTypes();
    auto wait=[&] {
        while (!IsReady()) {
            if (host.wait) host.wait(33);
            else std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
    };
    try {
        Group files[]={{"scmresource",Type<RScmResource>},{"scaresource",Type<RScaResource>},
                       {"d3dtextureresource",Type<RD3DTextureResource>}};
        auto list=List(sim.mLua,"PreloadUnits");
        if (list.State()) {
            for (LuaTableIterator it(list);it;++it)
                // PreloadUnits is keyed by unit ID. GetPrefetchList below uses the values.
                UnitFiles(sim,Name(it.Key()),files[0].names,files[2].names,files[1].names);
        }
        Request(files,3,mPending,host);
    } catch (const LuaRuntimeError&) {
        // The first asset pass resumes at its pending-request check.
    }
    wait();

    Group groups[]={{"d3dtextureresource",Type<RD3DTextureResource>},
                    {"scaresource",Type<RScaResource>},{"batchtexturedata",Type<SBatchTextureData>},
                    {"scmresource",Type<RScmResource>},{"otherscmresource",Type<RScmResource>},
                    {"otherscaresource",Type<RScaResource>},
                    {"othertextureresource",Type<RD3DTextureResource>},
                    {"otherbatchtexturedata",Type<SBatchTextureData>}};
    try {
        auto list=List(sim.mLua,"GetPrefetchList");
        if (list.State()) {
            for (auto& group:groups) {
                auto names=LuaRawField(list,group.key);
                if (!LuaIsTable(names)) continue;
                for (LuaTableIterator it(names);it;++it) group.names.push_back(Name(it.Value()));
            }
        }
        Request(groups,8,mPending,host);
    } catch (const LuaRuntimeError&) {
        // As above, the outstanding requests still need to finish.
    }
    wait();
    mMeshes.reserve(SimVectorCount<8>(groups[4].names.size()));               // 0x8804a0
    for (auto& name:groups[4].names) {
        auto& manager=host.resources ? *host.resources:ResourceManager::Get();
        if (auto mesh=manager.Get(name.c_str(),nullptr,Type<RScmResource>()))
            mMeshes.push_back(std::move(mesh));
    }
}
} // namespace Moho
