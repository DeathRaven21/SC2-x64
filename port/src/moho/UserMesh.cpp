#include "UserMesh.h"
#include "UnitSubmission.h"
#include "UserEntityPose.h"
#include "MatrixOps.h"
#include "BeamGeometry.h"
#include "EffectVisibility.h"
#include "ScmFactory.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {
// The player frame holds the shared skeleton source separately from the
// selected LOD. An empty model has no primary resource.
std::shared_ptr<RScmResource> Primary(const SSTIEntityVariableData& data) {      // 0x9df7c0
    if (!data.mMesh || data.mMesh->mLODs.empty()) return {};
    return data.mScmResource;
}

int SelectLOD(const RMeshBlueprint& mesh,float distance,const UserMeshOptions& settings) {
    const int count=int(mesh.mLODs.size());
    if (!count) return -1;
    if (settings.forceLOD>=0 && settings.forceLOD<count) return settings.forceLOD; // 0x9e1e33
    int first=mesh.mLODReduceImmune ? 0 : std::clamp(settings.reduceLOD,0,count-1);
    for (int i=first;i<count;++i) {                                            // 0x9df8b0
        float limit=mesh.mLODs[i].mLODCutoff;
        if (!(limit>0)) return i;
        if (i==count-1) limit+=settings.fadeDistance;
        if (distance<=limit) return i;
    }
    return -1;
}

bool Sections(const RScmResource& scm,const RMeshBlueprintLOD& lod,int set,
              std::vector<UserMeshSection>& result) {
    if (lod.mMaterialSets.empty()) return false;
    auto index=draw::UnitMaterialSet(set,lod.mMaterialSets.size());
    const auto& materials=lod.mMaterialSets[index].mMaterials;
    if (materials.empty()) return false;
    const auto& h=scm.Header();
    if (std::int32_t(h.version)<=5) {
        result.push_back({{0,h.indices/3,0,0,h.vertices},&materials.front()});
        return true;
    }
    for (const auto& part:scm.Materials()) {
        if (part.firstIndex>h.indices || part.triangles>(h.indices-part.firstIndex)/3 ||
            part.firstVertex>h.vertices || part.vertices>h.vertices-part.firstVertex) {
            result.clear();
            return false;
        }
        // The final material is reused if the mesh exposes more sections.
        auto index=std::min(result.size(),materials.size()-1);                // 0x9deabf
        result.push_back({part,&materials[index]});
    }
    return !result.empty();
}

void Palette(CAniPose& pose,const RScmResource& scm,float scale,
             std::vector<SkinMatrix>& result) {
    const auto& used=scm.UsedBones();
    result.assign(used.size(),SkinMatrix{});
    bool remap=pose.mMesh.get()!=&scm;
    std::vector<const char*> names,primary;
    if (remap) {
        names=scm.BoneNames();
        primary=pose.mMesh->BoneNames();
    }
    for (std::size_t i=0;i<used.size();++i) {
        unsigned bone=used[i];
        if (remap) {                                                         // 0x9ec83b, 0x9ee330
            auto match=std::find_if(primary.begin(),primary.end(),[name=names[bone]](const char* p) {
                return std::strcmp(p,name)==0;
            });
            bone=match==primary.end() ? 0 : unsigned(match-primary.begin());
        }
        // Hidden bones retain their all-zero rows. SCM upload compacts bone
        // indices in this same first-use order.
        pose.GetSkinMatrix(int(bone),scale,result[i]);                        // 0x9edb10
    }
}
void ClearGeometry(UserMesh& m) {
    m.sections.clear();
    m.palette.clear();
    m.resource.reset();
    m.lod=nullptr;
    m.lodIndex=-1;
    m.opacity=0;
}
} // namespace

bool UserMesh::SelectGeometry(const RMeshBlueprint& model,std::shared_ptr<RScmResource> primary,
                              int materialSet,ResourceFactoryHost& resources,const draw::Camera& camera,
                              const UserMeshOptions& settings) {
    ClearGeometry(*this);
    if (!primary) return false;
    distance=EffectLOD(camera,transform.position);
    int index=SelectLOD(model,distance,settings);
    if (index<0) return false;
    const auto& level=model.mLODs[index];
    float fade=1;
    if (distance>model.mLODs.back().mLODCutoff+settings.fadeDistance) return false;
    if (unsigned(index+1)==model.mLODs.size() && level.mLODCutoff>0 && distance>level.mLODCutoff)
        fade-=(distance-level.mLODCutoff)/settings.fadeDistance;               // 0x9e1e9b
    if (fade<settings.minimumOpacity) return false;
    auto selected=index==0 ? primary : GetScmResource(resources,level.mMeshName.c_str());
    if (!selected || !Sections(*selected,level,materialSet,sections)) return false;
    resource=std::move(selected);
    lod=&level;
    lodIndex=index;
    opacity=fade;
    capacityStep=model.mUnknown84;
    return true;
}

bool UserMesh::SelectGeometry(const RMeshBlueprintLOD& level,std::shared_ptr<RScmResource> primary) {
    ClearGeometry(*this);
    if (!primary || !Sections(*primary,level,0,sections)) return false;
    resource=std::move(primary);
    lod=&level;
    lodIndex=0;
    opacity=1;
    return true;
}

void UserMesh::UpdatePalette(CAniPose& sample) {
    Palette(sample,*resource,scale,palette);
}

void UserMesh::Release() {
    body.reset();
    pose=CAniPose{};
    pose.mUserControls.clear();
    pose.mUserAnims.clear();
    manipulators.resize(0,{});
    lights={};
    ClearGeometry(*this);
}

bool UserMesh::Bind(const UserFrameReceiver::Record& record,const UserArmy* owner) {
    const auto& data=record.data;
    auto primary=Primary(data);
    if (!record.object || !primary) {
        if (body || resource || pose.mMesh) Release();
        return false;
    }
    const auto* poses=UserEntityPoses(record.object.get());
    auto* unit=dynamic_cast<const UserUnit*>(record.object.get());
    bool animated=unit ||
                  (poses ? bool((*poses)[1]) : !data.mUserAnimations.empty() || data.mUnknown11A);
    if (!body || body->primary!=primary || body->animated!=animated ||
        body->blueprint!=data.mMesh || body->animations!=data.mUserAnimations.size()) {
        Release();
        body=Body{record.pose.Scale(),primary,animated,data.mMesh,data.mUserAnimations.size()};
        if (animated) pose=CAniPose(body->axes.x,primary);
        castShadow=data.mMesh->mCastShadow && (unit || record.constant.mUnknown0C);
        if (unit && owner) {
            body->primaryColor=owner->mVariable.mPlayerColor;
            body->secondaryColor=owner->mVariable.mPlayerColor2;
        }
    } else if (!animated) body->axes=record.pose.Scale();                       // 0xaabf10
    if (animated) {                                                           // 0x9e0b90
        body->endpoints=poses ? *poses : UserPosePair{};
        auto& [previous,current]=body->endpoints;
        pose.SyncUserAnimations(data.mUserAnimations);
        if (previous && current) pose.BuildInterpolation(*previous,*current);
    }
    // 0xaabfbe. A scale-only update changes the static instance matrix.
    // Its sampled cull box is retained until another transform sample.
    if (!animated) {
        if (!body->motion) body->motion.emplace();
        if (!body->motion->Matches(data.mTransform44,data.mTransform28) || body->rate!=data.mUnknown60)
            body->motion->SetTransforms(body->stamp,data.mTransform44,data.mTransform28,*primary,body->axes);
        body->rate=data.mUnknown60;
    }
    scale=body->axes.x;
    materialSet=data.mUnknown110;
    const auto& hp=data.mUnknown1C;
    health=hp[1]>0 ? hp[0]/hp[1] : 1.f;                                      // 0xaac0d8
    manipulators=data.mUVManipulators;                                        // 0xaabf2f
    if (unit) ApplyUnitVisibility(*unit,data);
    else if (auto* visible=dynamic_cast<const UserFrameEntity*>(record.object.get()))
        body->shown=visible->mModelShown;
    else body->shown=data.mUnknown119 && data.mVisibility!=VIZMODE_Never;
    return true;
}

void UserMesh::ApplyUnitVisibility(const UserUnit& unit,const SSTIEntityVariableData& data) {
    if (!body) return;
    if (data.mVisibility==VIZMODE_Never) body->shown=false;
    else if (data.mVisibility==VIZMODE_Always) body->shown=data.mUnknown119;
    else if (data.mVisibility==VIZMODE_Intel) {
        unsigned movement=unsigned(unit.mUnitVariable.mMovement);
        bool mobile=movement>=1 && movement<=9;
        body->shown=data.mUnknown119 && (unit.mFlags698&(mobile ? 8u : 16u));
        if (mobile) return;
        // A stationary contact can remain visible after its current pose
        // stops arriving. Capture the weighted transforms only on transition.
        bool freeze=!(unit.mFlags698&8);
        if (body->frozen==freeze) return;                                       // 0x9e0860
        body->frozen=freeze;
        if (!freeze) fraction=-1;
        else if (unit.mPoses[1]) pose.CopyTransforms(*unit.mPoses[1]);
    }
}

void UserMesh::SampleTransform(const SSTIEntityVariableData& data,float fraction) {
    const auto& primary=body->primary;
    const auto& from=data.mTransform44;
    const auto& to=data.mTransform28;
    this->fraction=fraction;
    body->poseDirty=Animated() && !body->frozen;
    if (!Animated()) {
        body->motion->Update(++body->stamp,fraction,*primary,body->axes,false);
        transform=body->motion->Transform();
    } else {
        transform.position=from.position+(to.position-from.position)*fraction; // 0x9e0fb2
        transform.rotation=draw::Rotation::Load(draw::Nlerp(from.rotation,to.rotation,fraction));
    }
}

void UserMesh::InterpolatePose(unsigned tick,float fraction,const AnimCamera* camera) const {
    auto& [previous,current]=body->endpoints;
    if (previous && current) {
        pose.Interpolate(fraction,*previous,*current,int(body->primary->Header().bones),
                         tick,camera);
    } else {
        pose.ResetBones();
        pose.UpdateUserAnimations(tick,fraction);
    }
}

CAniPose& UserMesh::ResolvePose(unsigned tick,const AnimCamera* camera) const {
    if (body && body->poseDirty) {
        pose.SetTransform(transform);                                         // 0x9e1140
        InterpolatePose(tick,fraction,camera);
        body->poseDirty=false;
    }
    return pose;
}

CAniPose* UserMesh::RefreshPose(unsigned tick,const AnimCamera* camera) const {
    if (!body || !body->animated || body->frozen) return nullptr;
    auto& [previous,current]=body->endpoints;
    if (previous && current) pose.BuildInterpolation(*previous,*current);
    InterpolatePose(tick,fraction,camera);
    return &pose;
}

bool UserMesh::SampleAttachment(const UserFrameReceiver::Record& record,unsigned tick,float fraction,
                                int bone,VTransform& out,const AnimCamera* camera) {
    if (!Bind(record)) return false;
    SampleTransform(record.data,fraction);
    if (bone!=-1 && Animated()) {
        out=VTransform::Load(ResolvePose(tick,camera).World(bone));
    } else out=transform;
    return true;
}

bool UserMesh::Update(const UserFrameReceiver::Record& record,ResourceFactoryHost& resources,
                      const draw::Camera& camera,unsigned tick,float fraction,
                      const UserMeshOptions& settings) {
    const auto& data=record.data;
    if (!Bind(record) || !body->shown) {
        ClearGeometry(*this);
        return false;
    }
    SampleTransform(data,fraction);
    const auto& primary=body->primary;
    bool selected=SelectGeometry(*data.mMesh,primary,materialSet,resources,camera,settings);
    if (!selected && data.mOrnaments.empty()) return false;
    ResolvePose(tick,settings.animationCamera);
    if (Animated() && selected) UpdatePalette(pose);
    this->tick=tick;
    this->fraction=fraction;
    return selected;
}
} // namespace Moho
