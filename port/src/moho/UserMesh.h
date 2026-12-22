#pragma once
#include "AniPose.h"
#include "Camera.h"
#include "MeshBlueprint.h"
#include "MeshSettings.h"
#include "ScmResource.h"
#include "UserFrame.h"
#include "UserMeshMotion.h"
#include <optional>

namespace Moho {
struct ResourceFactoryHost;

struct UserMeshOptions {
    int reduceLOD=draw::MeshSettings::reduceLOD,forceLOD=draw::MeshSettings::forceLOD;
    float fadeDistance=draw::MeshSettings::dissolve,minimumOpacity=draw::MeshSettings::dissolveCutoff;
    const AnimCamera* animationCamera=nullptr;
};

struct UserMeshSection {
    ScmMaterial geometry{};
    const RMeshMaterialBlueprint* material=nullptr;
};

// Keep one per visible entity. Its resources and render pose are owned here.
// Blueprint pointers are borrowed for the lifetime of the player's rules.
class UserMesh {
public:
    // Bind a frame record before querying the render tree. Sampling can be
    // delayed until the view contains the model.
    bool Bind(const UserFrameReceiver::Record&,const UserArmy* owner=nullptr); // 0xaab540, 0xab6840
    void ApplyUnitVisibility(const UserUnit&,const SSTIEntityVariableData&); // 0xab7070
    // An effect can be visible when its source model falls outside the
    // view. Resolve its transform without selecting a render LOD.
    bool SampleAttachment(const UserFrameReceiver::Record&,unsigned tick,float fraction,int bone,
                          VTransform& out,const AnimCamera* camera=nullptr);
    // Resolve the dirty pose once for attachments or palette upload. A
    // separate depth pass can request a fresh blend of the same endpoints.
    CAniPose& ResolvePose(unsigned tick,const AnimCamera* camera=nullptr) const; // 0x9d3ce0
    CAniPose* RefreshPose(unsigned tick,const AnimCamera* camera=nullptr) const; // 0x9e0920
    void Release();                                                            // 0xaab770
    bool Update(const UserFrameReceiver::Record&,ResourceFactoryHost&,const draw::Camera&,
                unsigned tick,float fraction,const UserMeshOptions& options={});
    // Shared by animated unit bodies and static render attachments. Uses
    // transform.position for the reference plane and distance fade.
    bool SelectGeometry(const RMeshBlueprint&,std::shared_ptr<RScmResource> primary,int materialSet,
                        ResourceFactoryHost&,const draw::Camera&,const UserMeshOptions& options={});
    bool SelectGeometry(const RMeshBlueprintLOD&,std::shared_ptr<RScmResource> primary);
    void UpdatePalette(CAniPose&);
    bool PaletteDirty() const { return paletteDirty; }                          // 0x9ebf90
    void ClearPaletteDirty() { paletteDirty=false; }                           // 0x9ebfa0
    std::shared_ptr<RScmResource> PaletteSource() const { return paletteSource; } // 0x9ebfb0
    void SetPaletteSource(std::shared_ptr<RScmResource> source) {
        paletteSource=std::move(source);                                       // 0x9ebfe0
    }
    std::shared_ptr<RScmResource> resource;
    const RMeshBlueprintLOD* lod=nullptr;
    int lodIndex=-1;
    float scale=1,distance=0,opacity=0;
    VTransform transform{{1,0,0,0},{}};
    mutable CAniPose pose;
    std::vector<SkinMatrix> palette;                                           // packed vertex index order
    std::vector<UserMeshSection> sections;

    // Values consumed by the instance and optional per-material UV streams.
    struct Light {
        gpg::Vector3 position{};
        float radius=0;
        std::uint8_t index=0;
    };
    std::array<std::optional<Light>,2> lights;
    STIUVManipulators manipulators;
    int capacityStep=1;
    unsigned tick=0;
    float fraction=1,health=1,effect=0;
    // The skeleton uses the first axis as its scale. Spatial bounds and
    // static instance transforms use all three.
    struct Body {
        gpg::Vector3 axes;
        std::shared_ptr<RScmResource> primary;
        bool animated=false;
        const RMeshBlueprint* blueprint=nullptr;
        std::size_t animations=0;
        unsigned primaryColor=0xffffffff,secondaryColor=0xffffffff;
        bool shown=true,frozen=false;
        float rate=1;
        unsigned stamp=0;
        std::optional<UserMeshMotion> motion{};
        std::array<std::shared_ptr<CAniPose>,2> endpoints{};                  // 0x9e0b90
        mutable bool poseDirty=false;
    };
    std::optional<Body> body;
    bool castShadow=true;
    int materialSet=0;
    bool Animated() const { return !body || body->animated; }
    gpg::Vector3 Scale() const { return body ? body->axes : gpg::Vector3{scale,scale,scale}; }
    const std::shared_ptr<RScmResource>& PrimaryModel() const {
        if (body) return body->primary ? body->primary : resource;
        return pose.mMesh ? pose.mMesh : resource;
    }
private:
    // A lower LOD can use a different set of bones from the primary model.
    // Keep its source alive until the next palette replaces it.
    std::shared_ptr<RScmResource> paletteSource;
    mutable bool paletteDirty=true;
    void SampleTransform(const SSTIEntityVariableData&,float fraction);
    void InterpolatePose(unsigned tick,float fraction,const AnimCamera*) const;
};
} // namespace Moho
