#pragma once
#include "LuaBinder.h"
#include "gpg/Geometry.h"
#include <functional>
#include <list>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Moho {
class CAniPose;
class CD3DBatchTexture;
class BatchTextureCache;
struct IGlyphRenderer;
class RRuleGameRules;
class RMeshBlueprint;
class RScmResource;
struct ResourceFactoryHost;
inline std::string CommandFeedbackTechnique="TSelectionBracket";               // 0x108b720

// Client command markers. The renderer consumes the resolved mesh, pose
// and scale. It can keep its own scene object past an explicit removal.
struct CommandBlip {
    gpg::Vector3 position{};
    std::string mesh,texture,blueprint;
    std::optional<std::string> animation;
    float scale=1;
};

struct FeedbackMarker {
    unsigned id=0,createdAt=0;
    float age=0,duration=-1,lifetimeTicks=0;
    gpg::Vector3 position{};
    float scale=1;
    std::string texture;
    bool animated=false;
    std::shared_ptr<RScmResource> mesh;
    std::shared_ptr<CAniPose> pose;
    std::shared_ptr<CD3DBatchTexture> sprite;
    unsigned color=~0u;
    float angle=0,rotateSpeed=0,rotationMax=0;
    const RMeshBlueprint* visual=nullptr; // borrowed from the session rules
};

class CommandFeedback {
public:
    explicit CommandFeedback(ResourceFactoryHost& resources) : mResources(resources) {}
    RRuleGameRules* rules=nullptr;
    unsigned tick=0;
    // A live viewport owns the atlas used by all of its ground markers.
    BatchTextureCache* textures=nullptr;
    std::function<void(const FeedbackMarker&)> created,expired;
    unsigned Add(const CommandBlip&,float duration);                           // 0xa58860
    unsigned AddTexture(lua_State*,const char*,float,unsigned,gpg::Vector3,
                        float speed,float limit,float duration);               // 0xa58600
    void Remove(unsigned);                                                     // 0xa58f30
    void Advance(float seconds);                                               // 0xa58f60
    // PrimBatcher supplies these operations. Offscreen clients can also
    // capture the same commands without opening a graphics device.
    template<class Batch>
    void Draw(Batch& batch,const gpg::Matrix4& view,const gpg::Matrix4& projection) const { // 0xa59010
        if (mMarkers.empty()) return;
        batch.Flush();
        batch.Select(CommandFeedbackTechnique.c_str());
        batch.SetTransforms(view,projection);
        DrawTextures(batch);
        batch.Flush();
    }
    const auto& Markers() const { return mMarkers; }
private:
    void DrawTextures(IGlyphRenderer&) const;
    void InitTechnique(lua_State*);                                            // 0xa58490
    ResourceFactoryHost& mResources;
    bool mInitialized=false;
    unsigned mNext=0;
    std::list<FeedbackMarker> mMarkers;                                        // 0x18efe30
};

class CommandFeedbackLuaBindings {
public:
    CommandFeedbackLuaBindings(LuaInitGroups&,CommandFeedback&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
