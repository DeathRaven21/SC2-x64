#include "ScmResource.h"
#include "DrawBounds.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Moho {
namespace {
template<class T> T Read(const char* p) {
    T value;
    std::memcpy(&value,p,sizeof value);
    return value;
}

int DominantAxis(const gpg::Vector3& delta) {                                  // 0x5d9b50
    int i=std::fabs(delta.y)>std::fabs(delta.x) ? 1 : 0;
    return std::fabs(delta.z)>std::fabs(delta[i]) ? 2 : i;
}

void Include(gpg::AxisAlignedBox& box,const gpg::Vector3& p) {                 // 0x5d9b90
    for (int i=0;i<3;++i) {
        if (!(p[i]>box.low[i])) box.low[i]=p[i];
        if (p[i]>box.high[i]) box.high[i]=p[i];
    }
}
} // namespace

std::shared_ptr<RScmResource> RScmResource::Create(const char* path,gpg::MemBuffer<char> data) {
    if (!path || data.Size()<sizeof(ScmHeader)) return {};
    auto resource=std::shared_ptr<RScmResource>(new RScmResource);
    if (!resource->Initialize(path,std::move(data))) return {};
    return resource;
}

bool RScmResource::Initialize(const char* path,gpg::MemBuffer<char> data) {
    mName=path;
    mBytes=std::move(data);
    mHeader=Read<ScmHeader>(mBytes.mBegin);
    const auto& h=mHeader;
    auto fits=[size=mBytes.Size()](unsigned offset,unsigned count,size_t stride) {
        return offset<=size && count<=(size-offset)/stride;
    };
    if (!h.bones || !fits(h.boneOffset,h.bones,sizeof(ScmBone)) ||
        !fits(h.vertexOffset,h.vertices,sizeof(ScmVertex)) ||
        !fits(h.indexOffset,h.indices,sizeof(std::uint16_t)) ||
        (h.weightOffset && !fits(h.weightOffset,h.vertices,sizeof(ScmWeights))) ||
        (std::int32_t(h.version)>5 && !fits(h.materialOffset,h.materials,sizeof(ScmMaterial))))
        return false;

    mBounds=draw::EmptyBox();
    for (unsigned i=0;i<h.vertices;++i) Include(mBounds,Vertex(i).position);
    auto extent=mBounds.high-mBounds.low;
    mSize=extent[DominantAxis(extent)]*1.2f;

    // 0x5d6530. The game walks the packed names in order independently of
    // the offsets in individual bone records. Keep them after GPU upload.
    auto* first=mBytes.mBegin+0x40;
    auto* name=first;
    for (unsigned i=0;i<h.bones;++i) {
        auto* end=static_cast<char*>(std::memchr(name,0,mBytes.mEnd-name));
        if (!end) return false;
        name=end+1;
        int parent=Bone(i).parent;
        if (parent < -1 || parent>=int(i)) return false;
    }
    mNames.assign(first,name);
    if (std::int32_t(h.version)>5) {
        mMaterials.resize(h.materials);
        if (h.materials) std::memcpy(mMaterials.data(),mBytes.mBegin+h.materialOffset,
                                     h.materials*sizeof(ScmMaterial));
    }

    // Bounds use the first bone, even when its weight byte is zero.
    for (unsigned i=0;i<h.vertices;++i)
        if (Vertex(i).bones[0]>=h.bones) return false;
    mSkeleton=std::make_shared<CAniResourceSkel>(*this);
    std::vector<bool> used(h.bones);
    for (unsigned i=0;i<h.vertices;++i) {
        auto v=Vertex(i);
        auto weights=Weights(i);
        for (int lane=0;lane<4;++lane) {
            if (!weights[lane]) continue;
            mInfluences=std::max(mInfluences,lane+1);
            unsigned index=v.bones[lane];
            if (index>=h.bones) return false;
            if (!used[index]) {
                used[index]=true;
                mUsedBones.push_back(index);
            }
        }
    }
    return true;
}

RScmResource::~RScmResource() {
    mIndexBuffer.reset();
    mVertexBuffer.reset();
    mFormat.reset();
}

std::vector<const char*> RScmResource::BoneNames() const {
    std::vector<const char*> result(mHeader.bones);
    auto* name=mNames.data();
    for (auto& p:result) {
        p=name;
        name+=std::strlen(name)+1;
    }
    return result;
}

ScmBone RScmResource::Bone(unsigned i) const {
    if (!mBytes.mBegin || i>=mHeader.bones) return {};
    return Read<ScmBone>(mBytes.mBegin+mHeader.boneOffset+i*sizeof(ScmBone));
}

ScmVertex RScmResource::Vertex(unsigned i) const {
    if (!mBytes.mBegin || i>=mHeader.vertices) return {};
    return Read<ScmVertex>(mBytes.mBegin+mHeader.vertexOffset+i*sizeof(ScmVertex));
}

ScmWeights RScmResource::Weights(unsigned i) const {
    if (!mBytes.mBegin || i>=mHeader.vertices) return {};
    if (!mHeader.weightOffset) return {255,0,0,0};
    return Read<ScmWeights>(mBytes.mBegin+mHeader.weightOffset+i*sizeof(ScmWeights));
}

const char* RScmResource::Indices() const {
    return mBytes.mBegin ? mBytes.mBegin+mHeader.indexOffset : nullptr;
}
} // namespace Moho
