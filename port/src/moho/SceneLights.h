#pragma once
#include "DynamicLight.h"
#include "DynamicLightPool.h"
#include "TerrainDraw.h"
#include "UserMesh.h"
#include <array>
#include <functional>
#include <map>

namespace Moho {
class ShaderPrograms;
namespace draw {

// One owner per ID pool, shared across all cameras. The player consumes
// every simulation update even if drawing is skipped. Light IDs live
// until removal, expiration or shutdown.
class SceneLights {
public:
    explicit SceneLights(DynamicLightPool& pool=DynamicLightPool::Get(),SharedRandom* random=nullptr)
        : ids(pool),lights(random) {}
    ~SceneLights() { Clear(); }
    SceneLights(const SceneLights&)=delete;
    SceneLights& operator=(const SceneLights&)=delete;
    void Apply(const SimFrame&);
    unsigned Create(gpg::Vector3 position,gpg::Vector3 direction,float radius,
                    int index,int tick);                                      // 0x9d41c0, 0x9d41e0
    void SetAttachment(unsigned id,EntId,int bone);                           // 0x9d4230
    void SetPosition(unsigned id,gpg::Vector3);                               // 0x9d4480
    void SetDirection(unsigned id,gpg::Vector3);                              // 0x9d4590
    void SetRadius(unsigned id,float);                                        // 0x9d4610
    void SetIndex(unsigned id,int);                                           // 0x9d4720
    void Clear();                                                            // 0x9d3ea0
    void Prepare(UserFrameReceiver&,const Camera&,float fraction);
    using Locate=std::function<bool(EntId,int,VTransform&)>;
    using Visible=std::function<bool(gpg::Rect2f)>;
    void Prepare(int tick,float fraction,const Frustum&,const Locate&,const Visible&); // 0x9d4860
    TerrainLights* Lights() { return &lights; }
    void Bind(ShaderPrograms&) const;                                         // 0x9d51b0
    unsigned Count() const { return unsigned(entries.size()); }
    unsigned DirectionCount() const { return count; }
    const auto& Directions() const { return directions; }
    const TerrainLight* Find(unsigned id) const;

private:
    struct Entry {
        TerrainLight light;
        TerrainLights::Node* node=nullptr;
        EntId entity{0xf0000000u};
        int bone=-1,created=0;
        float radius=0,fadeIn=0,duration=0,fadeOut=0;
        double age=0;
        bool removed=false;
        float Radius() const;                                                 // 0x9d52c0
        bool Attached() const { return (entity.value>>28)!=15; }
        void Refit(TerrainLights&);
        void Detach(TerrainLights&);
    };
    struct Attachment {
        ScopedWeakPtr<UserEntity> owner;
        UserMesh model;
        bool used=false;
    };
    DynamicLightPool& ids;
    TerrainLights lights;
    std::map<unsigned,Entry> entries;
    std::map<unsigned,Attachment> attachments;
    std::array<gpg::Vector4,32> directions{};
    unsigned count=0;
    Entry* ActiveEntry(unsigned id);
    void Set(const DynamicLight&,int);                                        // 0x9d3fd0, 0x9d4290
    void Remove(unsigned id);                                                // 0x9d47a0
};
} // namespace draw
} // namespace Moho
