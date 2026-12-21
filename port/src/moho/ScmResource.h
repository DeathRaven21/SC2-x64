#pragma once
#include "AniSkel.h"
#include "gpg/MemBuffer.h"
#include <array>
#include <cstdint>

namespace gpg::gal {
class IndexBuffer;
class VertexBuffer;
class VertexFormat;
}

namespace Moho {

// The first 0x38 bytes precede the NAME marker and the NUL-separated names
// at +0x40. Only versions after five contain a material span.
struct ScmHeader {
    std::uint32_t signature,version,boneOffset,weightedBones;
    std::uint32_t vertexOffset,weightOffset,vertices,indexOffset,indices;
    std::uint32_t infoOffset,infoSize,bones,materialOffset,materials;
    unsigned MaterialCount() const { return std::int32_t(version)>5 ? materials : 1; }
};
struct ScmBone {
    gpg::Matrix4 inverse;
    gpg::Vector3 position;
    draw::Rotation rotation;
    std::uint32_t nameOffset;
    std::int32_t parent;
    std::uint32_t extra[2];
};
struct ScmVertex {
    gpg::Vector3 position,normal,tangent,binormal;
    float uv[2],uv2[2];
    std::uint8_t bones[4];
};
struct ScmMaterial {
    std::uint32_t nameOffset,triangles,firstIndex,firstVertex,vertices;
};
using ScmWeights=std::array<std::uint8_t,4>;
static_assert(sizeof(ScmHeader)==0x38 && sizeof(ScmBone)==0x6c && sizeof(ScmVertex)==0x44);
static_assert(sizeof(ScmMaterial)==0x14 && sizeof(ScmWeights)==4);

class RScmResource final : public std::enable_shared_from_this<RScmResource> {
public:
    static std::shared_ptr<RScmResource> Create(const char*,gpg::MemBuffer<char>); // 0x5d8840
    ~RScmResource();                                                          // 0x5d7b50
    RScmResource(const RScmResource&)=delete;
    RScmResource& operator=(const RScmResource&)=delete;

    const ScmHeader& Header() const { return mHeader; }
    const gpg::MemBuffer<char>& Bytes() const { return mBytes; }
    ScmBone Bone(unsigned index) const;
    ScmVertex Vertex(unsigned index) const;
    ScmWeights Weights(unsigned index) const;
    const char* Indices() const;
    const std::vector<ScmMaterial>& Materials() const { return mMaterials; }
    const std::vector<unsigned>& UsedBones() const { return mUsedBones; }
    const std::shared_ptr<CAniResourceSkel>& Skeleton() const { return mSkeleton; }
    const gpg::AxisAlignedBox& Bounds() const { return mBounds; }
    float Size() const { return mSize; }
    int Influences() const { return mInfluences; }
    std::vector<const char*> BoneNames() const;                               // 0x5d84c0

    bool Upload(bool createBuffers=true);
    void DiscardImage();
    bool Uploaded() const { return mUploaded; }
    const auto& IndicesBuffer() const { return mIndexBuffer; }
    const auto& VerticesBuffer() const { return mVertexBuffer; }
    const auto& Format() const { return mFormat; }
    const auto& FormatWithStream2() const { return mFormatWithStream2; }

    std::string mName;
private:
    RScmResource()=default;
    bool Initialize(const char*,gpg::MemBuffer<char>);                        // 0x5d7650
    gpg::MemBuffer<char> mBytes;
    ScmHeader mHeader{};
    std::shared_ptr<CAniResourceSkel> mSkeleton;
    gpg::AxisAlignedBox mBounds{};
    float mSize=0;
    int mInfluences=0;
    bool mUploaded=false;
    std::shared_ptr<gpg::gal::IndexBuffer> mIndexBuffer;
    std::shared_ptr<gpg::gal::VertexBuffer> mVertexBuffer;
    std::shared_ptr<gpg::gal::VertexFormat> mFormat,mFormatWithStream2;
    std::vector<char> mNames;
    std::vector<ScmMaterial> mMaterials;
    std::vector<unsigned> mUsedBones;
};
} // namespace Moho
