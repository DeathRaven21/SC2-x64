#pragma once
#include "MeshCache.h"
#include "UnitQueue.h"
#include "gpg/DListNode.h"

namespace Moho::draw {
class MeshInstance;

// The renderer links the owners of the live LOD streams. It does not own
// the models. A full reset unlinks its head and leaves callers free to
// release or reattach their models later.
class MeshRenderer {
public:
    class Owner : private gpg::DListNode {
        friend class MeshRenderer;
    public:
        Owner()=default;
        Owner(const Owner&)=delete;
        Owner& operator=(const Owner&)=delete;
        virtual ~Owner() { Unlink(); }
        void Attach(MeshRenderer& renderer) { MoveToTailOf(&renderer.owners); }
        void Detach() { Unlink(); }
        virtual void ResetStreams(bool release)=0;                            // 0x9e13d0, 0x9e13e0
    };

    MeshRenderer()=default;                                                   // 0x9e13f0
    MeshRenderer(const MeshRenderer&)=delete;
    MeshRenderer& operator=(const MeshRenderer&)=delete;
    virtual ~MeshRenderer();                                                  // 0x9e1530, 0x9e15d0
    static MeshRenderer& Get();                                               // 0x9e2b20
    void Reset(bool full);                                                    // 0x9e2980, 0x9e2a60
    void ReleaseStreams();                                                    // 0x9e28d0
    bool Empty() const { return owners.Empty(); }
    MeshCache& Meshes() { return meshes; }
    SpatialTree& Tree() { return spatial; }
    std::unique_ptr<MeshInstance> Create(ResourceFactoryHost&,unsigned tick,
        unsigned primaryColor,unsigned secondaryColor,const RMeshBlueprint*,
        const gpg::Vector3& scale,bool animated,MeshMaterialPtr material={}); // 0x9e1740

    std::unique_ptr<MeshInstance> Create(unsigned tick,unsigned primaryColor,
        const gpg::Vector3& scale,bool animated,float cutoff,
        std::shared_ptr<RScmResource>,MeshMaterialPtr material={});             // 0x9e1940

    using LightPaths=std::array<std::string,4>;
    void SetLighting(CVirtualFileSystem&,const LightPaths&);                   // 0x9e2d90
    const LightPaths& Lighting() const { return lighting; }

    // Color, depth and reflection use separate queues. The owning view
    // retains a copy of the sorted groups for its later submissions.
    UnitQueue::Pass passes[3];
private:
    void ResetOwners(bool release);
    gpg::DListNode owners;
    LightPaths lighting;
    MeshCache meshes;
    SpatialTree spatial;
};

} // namespace Moho::draw
