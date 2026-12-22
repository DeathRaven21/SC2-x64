#include "scm_resource.h"
#include "../unitstreams_fixture.h"
#include <memory>

namespace streams {
using scm32::Word;
static U deviceTable[17],*device=deviceTable,bufferTable[4];

struct Buffer {
    U* vtable=bufferTable;
    Bytes storage;
    explicit Buffer(U* context):storage(context[3],context[4]) {
        Check(context[1]==3 && context[2]==2 && !(context[5]&255));
    }
    static void* __thiscall Lock(Buffer* self,U offset,U size,U flags) {
        return self->storage.Lock(offset,size,flags);
    }
    static void __thiscall Unlock(Buffer* self) { self->storage.Unlock(); }
};
static std::vector<std::unique_ptr<Buffer>> buffers;
static U* __thiscall Context(U** p) {
    Check(p==&device);
    static U context[12]{};
    context[1]=api;
    context[4]=256;
    return context;
}
static U* __thiscall Create(U** p,U* out,U* context) {
    Check(p==&device);
    auto& b=buffers.emplace_back(std::make_unique<Buffer>(context));
    out[0]=P(b.get());
    out[1]=0;
    return out;
}
struct alignas(32) Object {
    U data[108]{},lamp[2][24]{};
    UV uv[4]{};
    alignas(16) float palette[96]{};
    void Initialize(const Instance& v,U source,const Sample& s,U frame) {
        for (unsigned i=0;i<2;++i) {
            const auto& light=v.lights[i];
            std::memcpy(lamp[i]+1,light.position,sizeof light.position);
            lamp[i][0x34/4]=Bits(light.radius);
            lamp[i][0x50/4]=light.index;
            data[0x18/4+i]=i<s.Lights(frame)?P(lamp[i]):0;
        }
        auto scale=v.Scale();
        Call(0x9e0a20,{P(scale.data()),P(data)});
        data[0x58/4]=Bits(v.health);
        data[0x5c/4]=Bits(v.effect);
        std::memcpy(data+0xa0/4,v.root,sizeof v.root);
        std::memcpy(uv,v.uv,sizeof uv);
        data[0x1a8/4]=P(uv);
        data[0x1ac/4]=P(uv+v.count);
        // Precomputed animated palettes take the clean-resource branch.
        // Static meshes run the full quaternion and scale conversion.
        data[0xe0/4]=s.animated ? 1 : 0;
        data[0x16c/4]=P(palette);
        data[0x170/4]=!s.animated;
        data[0x174/4]=source;
        std::memcpy(palette,v.palette.data(),sizeof palette);
    }
};
struct Original {
    static void Setup() {
        scm32::Prepare();
        deviceTable[2]=P(reinterpret_cast<void*>(Context));
        deviceTable[15]=P(reinterpret_cast<void*>(Create));
        bufferTable[2]=P(reinterpret_cast<void*>(Buffer::Lock));
        bufferTable[3]=P(reinterpret_cast<void*>(Buffer::Unlock));
        Word(0x18f3238)=P(&device);
        Call(0xba90c0);
        Call(0xba92a0);
        Call(0xbb7510);
        Call(0x1098340);
        *reinterpret_cast<unsigned char*>(0x151ffa5)=1;
        Word(0x193560c)=1;
    }
    static void Finish() { Word(0x18f3238)=0; }
    scm32::Resource source;
    U batch[64]{},materialData[5][320]{},refs[10]{},materials[4]{};
    std::vector<Object> objects;
    std::vector<U> entries;
    explicit Original(const Sample& s) : objects(s.Count(1)),entries(s.Count(1)*10) {
        Check(source.Load("group.scm"));
        batch[0xc/4]=s.rows;
        batch[0x14/4]=std::min(72u,s.maxTriangles/(Word(source.mesh+0x58)/3));
        batch[0x18/4]=72/s.rows;
        batch[0x44/4]=source.mesh;
        for (U i=0;i<s.materials;++i) {
            refs[2*i]=P(materialData[i]);
            reinterpret_cast<char*>(materialData[i])[0x4e6]=s.AnimatedUV(i);
        }
        materials[1]=P(refs);
        materials[2]=materials[3]=P(refs+2*s.materials);
    }
    ~Original() {
        Call(0x9ecc10,{0,0,0,0,0,P(batch)});
        Check(!batch[8] && !batch[9] && !batch[0x94/4] && !batch[0x98/4] && !batch[0x9c/4]);
        buffers.clear();
        source.Drop();
    }
    void Submit(const Sample& s,U frame) {
        U n=s.Count(frame);
        for (U i=0;i<n;++i) {
            Instance instance(frame,i,s.rows);
            objects[i].Initialize(instance,source.mesh,s,frame);
            entries[10*i+9]=P(objects[i].data);
        }
        Word(0x18ca55c)=Bits(s.Fraction(frame));
        Word(0x19349e8+0x88)=frame/2;
        Word(0x19349e8+0x8c)=Bits(s.Fraction(frame));
        Call(0x9ecde0,{0,s.step},{P(batch),n,s.animated,P(materials)});
        U first=P(entries.data()),last=first+40*n;
        auto size=Call(0x9ed870,{},{P(batch),first,last,s.animated,s.Lights(frame)});
        Check(size==n);
        std::printf(" p%u/%u/%u ",size,batch[8],batch[7]);
        Words(reinterpret_cast<const void*>(batch[0x9c/4]),48*n*(s.animated?s.rows:1));
        Check(Call(0x9ed870,{},{P(batch),first,last,s.animated,0})==n);
        if ((s.rotations>2 && frame==4) || frame+1==s.rotations) {
            const U staging=batch[0x9c/4];
            Call(0x9ecac0,{},{P(batch)});
            Check(!batch[7] && !batch[8] && batch[3]==s.rows);
            Check(batch[0x9c/4]==staging && batch[0x44/4]==source.mesh);
            for (U i=0;i<6;++i)
                Check(!batch[0x4c/4+2*i] && !batch[0x50/4+2*i] && !batch[0x7c/4+i]);
        }
    }
};
} // namespace streams

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return streams::Run<streams::Original>(argc,argv);
}
