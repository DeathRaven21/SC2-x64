#include "UnitDiagnostics.h"
#include "UnitQueue.h"
#include "UserModelView.h"
#include "DebugDraw.h"
#include "AnimControl.h"
#include "ScaResource.h"
#include <cstdio>

namespace Moho::draw {
namespace {
void Outline(DebugDraw& draw,const Box3f& box) {
    draw.WireBox({box.center,{box.axis[0],box.axis[1],box.axis[2]},box.extent},0xffff0000u);
}

void Skeleton(const UserMesh& mesh,DebugDraw& draw,bool names) {               // 0x9e2f20
    auto* pose=mesh.RefreshPose(mesh.tick);
    if (!pose || !pose->mMesh || !pose->mMesh->Skeleton()) return;
    std::vector<gpg::Vector3> positions(mesh.PrimaryModel()->Header().bones);
    for (unsigned i=0;i<positions.size();++i) {
        const auto& transform=pose->World(int(i));
        draw.Axes(transform.position,transform.rotation,.2f);
        positions[i]=transform.position;
        auto* bone=pose->SourceBone(int(i));
        if (!bone) continue;
        if (i && unsigned(bone->parent)<positions.size())
            draw.Line(positions[bone->parent],positions[i],0xffffffffu);
        if (names) draw.labels.push_back({positions[i],bone->name,12,0xffffffffu});
    }
    Outline(draw,SampleModelBounds(mesh).box);
}

void BoneBoxes(const UserMesh& mesh,DebugDraw& draw) {                         // 0x9e3280
    auto* pose=mesh.RefreshPose(mesh.tick);
    if (!pose || !mesh.PrimaryModel()) return;
    for (unsigned i=0;i<mesh.PrimaryModel()->Header().bones;++i) {
        const auto& transform=pose->World(int(i));
        auto* bone=pose->SourceBone(int(i));
        if (!bone) continue;
        auto box=bone->bounds;                                                // 0x9ebcb0
        box.low=box.low*pose->mScale;
        box.high=box.high*pose->mScale;
        Outline(draw,TransformBox(box,transform));
    }
}

template<class Entries>
void Animations(DebugDraw& draw,gpg::Vector3 origin,const Entries& entries) {
    origin.y+=1.f;
    for (const auto& entry:entries) {
        if (!entry.mControl) continue;
        const auto& c=*entry.mControl;
        auto animation=c.Animation();                                         // 0x9d9df0
        if (!animation) continue;
        auto& path=animation->mName;
        auto name=path.substr(path.find_last_of('\\')+1);
        std::string line(name.size()+192,'\0');
        auto n=std::snprintf(line.data(),line.size(),"[%d] [%s] -- [%4.4f/%4.4f] -- [%2.2f]",
                             c.mId,name.c_str(),c.mSampleTime,animation->Header().duration,c.mFade.mValue);
        if (n>=0 && std::size_t(n)<line.size()) {
            line.resize(std::size_t(n));
            draw.labels.push_back({origin,std::move(line),12,0xffffffffu});
        }
        origin.y-=.2f;
    }
}
} // namespace

void DrawModelBones(const UnitQueue& queue,DebugDraw& draw,bool names) {
    for (auto& group:queue.groups)
        for (auto* mesh:group.models) Skeleton(*mesh,draw,names);
}

void DrawBoneBounds(const UnitQueue& queue,DebugDraw& draw) {
    for (auto& group:queue.groups)
        for (auto* mesh:group.models) BoneBoxes(*mesh,draw);
}

void DrawAnimationLabels(const UnitQueue& queue,DebugDraw& draw) {
    for (auto& group:queue.groups) {
        if (group.models.empty()) continue;
        const auto& lod=group.models.front()->resource;
        for (auto* mesh:group.models) {                                         // 0x9e34c0
            auto& pose=mesh->ResolvePose(mesh->tick);
            if (!mesh->body && !pose.mMesh) continue;
            Animations(draw,pose.mTransform.position,pose.mInterp);
            if (!lod) continue;
            auto [box,radius]=SampleModelBounds(*mesh);
            box.center.y+=radius;
            auto text=std::to_string(lod->UsedBones().size())+" -- "+std::to_string(lod->Influences());
            draw.labels.push_back({box.center,std::move(text),20,0xffffffffu});
        }
    }
}

void DrawModelAxes(const UnitQueue& queue,DebugDraw& draw) {
    for (auto& group:queue.groups)
        for (auto* mesh:group.models)
            draw.Axes(mesh->transform.position,mesh->transform.rotation,1.f);
}

void DrawAnimationList(const UnitQueue& queue,DebugDraw& draw) {
    for (auto& group:queue.groups) {
        for (auto* mesh:group.models) {                                         // 0x9e38e0
            auto& pose=mesh->ResolvePose(mesh->tick);
            if (mesh->body || pose.mMesh) Animations(draw,pose.mTransform.position,pose.mUserAnims);
        }
    }
}
} // namespace Moho::draw
