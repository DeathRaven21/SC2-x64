#include "ScaResource.h"
#include "PrefetchSet.h"
#include "ResourceArchiveContext.h"
#include "../gpg/FloatMath.h"
#include <cstring>

namespace Moho {
namespace {
template<class T> T Read(const char* p) {
    T value;
    std::memcpy(&value,p,sizeof value);
    return value;
}

void MoveScalarFirst(char* xyzw) {                                             // 0x5da050
    const float w=gpg::LoadX87(Read<float>(xyzw+12));
    std::memmove(xyzw+4,xyzw,12);
    std::memcpy(xyzw,&w,4);
}

struct RScaResourceTypeInfo final : gpg::RType {
    RScaResourceTypeInfo() {
        gpg::RTYPE_Register(&typeid(RScaResource),this,".?AVRScaResource@Moho@@");
    }
    const char* GetName() const override { return "RScaResource"; }
    void Init() override { mSize=sizeof(RScaResource); Finish(); }
};
} // namespace

bool RScaResource::Load(const char* name,gpg::MemBuffer<char> data) {
    if (!name || data.Size()<sizeof(ScaHeader)) return false;
    auto h=Read<ScaHeader>(data.mBegin);
    const size_t n=data.Size();
    if (h.dataOffset>n || n-h.dataOffset<sizeof(ScaTransform)) return false;
    char* root=data.mBegin+h.dataOffset;
    const size_t available=n-h.dataOffset-sizeof(ScaTransform);
    if (static_cast<std::int32_t>(h.version)<=100) {
        const size_t stride=8+sizeof(ScaTransform)*h.bones;
        if (h.frames>available/stride) return false;
        if (h.version<5) {
            MoveScalarFirst(root+12);
            char* frame=root+sizeof(ScaTransform);
            for (unsigned i=0;i<h.frames;++i,frame+=stride)
                for (unsigned j=0;j<h.bones;++j)
                    MoveScalarFirst(frame+8+sizeof(ScaTransform)*j+12);
        }
    }
    mName=name;
    mBytes=std::move(data);
    mHeader=h;
    // Keep original declared offsets even when a shipped file has padding
    // inconsistent with its header. Reject invalid spans before sampling.
    mValidTracks=false;
    if (static_cast<std::int32_t>(h.version)>100 && h.bones) {
        unsigned count;
        mValidTracks=Track(h.bones-1,count)!=nullptr;
    }
    return true;
}

const char* RScaResource::BoneName(unsigned index) const {
    if (index>=mHeader.bones || mHeader.nameOffset>=mBytes.Size()) return nullptr;
    auto* name=mBytes.mBegin+mHeader.nameOffset;
    for (unsigned i=0;;++i) {
        auto* end=static_cast<char*>(std::memchr(name,0,mBytes.mEnd-name));
        if (!end) return nullptr;
        if (i==index) return name;
        name=end+1;
    }
}

int RScaResource::Parent(unsigned index) const {
    if (index>=mHeader.bones || mHeader.linkOffset>mBytes.Size() ||
        index>=(mBytes.Size()-mHeader.linkOffset)/4) return -1;
    return Read<std::int32_t>(mBytes.mBegin+mHeader.linkOffset+4ull*index);
}

ScaTransform RScaResource::Root() const {
    return mBytes.mBegin ? Read<ScaTransform>(mBytes.mBegin+mHeader.dataOffset) : ScaTransform{};
}

bool RScaResource::DenseBone(unsigned frame,unsigned bone,ScaTransform& result) const {
    if (static_cast<std::int32_t>(mHeader.version)>100 ||
        frame>=mHeader.frames || bone>=mHeader.bones) return false;
    const size_t stride=8+sizeof(ScaTransform)*mHeader.bones;
    auto* frames=mBytes.mBegin+mHeader.dataOffset+sizeof(ScaTransform);
    result=Read<ScaTransform>(frames+frame*stride+8+bone*sizeof(ScaTransform));
    return true;
}

const char* RScaResource::Track(unsigned index,unsigned& count) const {
    if (index>=mHeader.bones) return nullptr;
    const char* p=mBytes.mBegin+mHeader.dataOffset+sizeof(ScaTransform);
    for (unsigned i=0;;++i) {
        if (mBytes.mEnd-p<4) return nullptr;
        count=Read<std::uint32_t>(p);
        p+=4;
        if (!count || count>size_t(mBytes.mEnd-p)/sizeof(ScaKey)) return nullptr;
        if (i==index) return p;
        p+=count*sizeof(ScaKey);
    }
}

bool RScaResource::FindKeys(int bone,float time,ScaKey& before,ScaKey& after) const {
    if (!mValidTracks) return false;
    unsigned count;
    auto* keys=Track(bone>0 ? unsigned(bone) : 0,count);
    if (!keys) return false;
    // The original stops on the first following key >= time, including
    // equality. COMISS/JBE also stops on unordered comparisons.
    unsigned i=1;
    while (i<count && time>Read<float>(keys+i*sizeof(ScaKey))) ++i;
    if (i==count) return false; // x86 would return a one-past second key
    before=Read<ScaKey>(keys+(i-1)*sizeof(ScaKey));
    after=Read<ScaKey>(keys+i*sizeof(ScaKey));
    return true;
}

std::shared_ptr<RScaResource> CScaResourceFactory::Load(const char* path) {
    auto result=std::make_shared<RScaResource>();
    if (!result->Load(path,(mRead ? mRead : DISK_CopyFile)(path))) return {};
    return result;
}

std::shared_ptr<RScaResource> GetScaResource(ResourceFactoryHost& host,const char* name) {
    return std::static_pointer_cast<RScaResource>(host.Get(name,nullptr,gpg::RTYPE_Of<RScaResource>()));
}

void SCA_RegisterReflection() {
    static RScaResourceTypeInfo descriptor;
    RegisterSharedResourceArchive<RScaResource,GetScaResource>();
    RegisterPrefetchType("anims",gpg::RTYPE_Of<RScaResource>());                 // 0x106a670
}
} // namespace Moho
