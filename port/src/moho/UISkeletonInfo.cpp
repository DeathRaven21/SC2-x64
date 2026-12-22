#include "UIConsole.h"
#include "EntityBlueprint.h"
#include "GameSort.h"
#include "ResourceManager.h"
#include "ScmFactory.h"
#include "UserMesh.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
void PrintBones(const RScmResource& source,const CAniPose& pose) {
    const auto names=source.BoneNames();
    auto bone=[&](unsigned i) {
        if (i<names.size())
            gpg::LOG_Printf(pose.IsVisible(int(i))?" [%d]  %s":" [%d]  %s [hidden]",int(i)+1,names[i]);
    };
    const auto count=source.Header().bones;
    const auto animated=std::min(source.Header().weightedBones,count);
    gpg::LOG_Printf("-------------------");
    gpg::LOG_Printf("%d animation bones:",int(animated));
    for (unsigned i=0;i<animated;++i) bone(i);
    gpg::LOG_Printf("");
    if (count==animated) gpg::LOG_Printf("No reference bones (all bones are sampled in animation).");
    else {
        gpg::LOG_Printf("-------------------");
        gpg::LOG_Printf("%d reference bones:",int(count-animated));
        for (unsigned i=animated;i<count;++i) bone(i);
    }
    gpg::LOG_Printf("");
    auto render=source.UsedBones();
    GameSort(render.begin(),render.end(),int(render.size()));                 // 0xa36020
    gpg::LOG_Printf("-------------------");
    gpg::LOG_Printf("%d render bones:",int(render.size()));
    for (auto i:render) bone(i);
    gpg::LOG_Printf("");
    gpg::LOG_Printf("");
}
} // namespace

void UIConsole::DumpSkeletonInfo() {                                           // 0xa35820
    auto& view=mSession?mSession->view:mView;
    if (!view.session) return;
    auto& selection=view.selected;
    for (auto it=selection.begin();it!=selection.end();) {
        if (!it->second.Get()) it=selection.erase(it);
        else ++it;
    }
    if (selection.size()!=1 || !mSession || !mSession->lookupMesh) return;
    auto* selected=selection.begin()->second.Get();
    auto* mesh=mSession->lookupMesh(*selected);
    if (!mesh) return;

    constexpr auto divider="*************************************************************************************";
    gpg::LOG_Printf(divider);
    gpg::LOG_Printf("");
    gpg::LOG_Printf("Unit: %s",selected->mBlueprint?selected->mBlueprint->mBlueprintId.c_str():"");
    gpg::LOG_Printf("");
    const auto& pose=mesh->ResolvePose(mesh->tick);
    auto* bp=mesh->body?mesh->body->blueprint:nullptr;
    if (bp) for (unsigned i=0;i<bp->mLODs.size();++i) {
        gpg::LOG_Printf("*********************************      LOD %d     ************************************",int(i));
        const auto& lod=bp->mLODs[i];
        std::shared_ptr<RScmResource> source;
        if (!i) source=mesh->body->primary;
        else if (mesh->lodIndex==int(i)) source=mesh->resource;
        else if (lod.mMeshName.empty()) {
            gpg::LOG_Printf("[lod has no meshlod]");
            continue;
        } else {
            // The player retains only the primary and selected render LOD.
            // Resolve the other levels through the same SCM resource cache.
            auto& host=mSession->resources?*mSession->resources:ResourceManager::Get();
            source=GetScmResource(host,lod.mMeshName.c_str());
        }
        if (source) PrintBones(*source,pose);
        else gpg::LOG_Printf("[lod has no scmresource]");
    }
    gpg::LOG_Printf(divider);
}
} // namespace Moho
