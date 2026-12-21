#pragma once
#include "prim_batch_fixture.h"
#include "batchatlas_fixture.h"

namespace render_test {
static void Expect(bool ok) { batchtest::Check(ok); }
static std::vector<unsigned char> storage[9];
static U locked;
static void* Map(U id,U first,U count,bool noOverwrite,bool discard) {
    Expect(id>=1 && id<=8 && !locked && !first && !noOverwrite && discard);
    Expect(id<=4 ? count<=8192 : count<=12288);
    locked=id;
    auto& bytes=storage[id];
    bytes.assign(count*(id<=4?24:2)+8,0xbd);
    std::printf("map%u/%u ",id,count);
    return bytes.data();
}
static void Unmap(U id) {
    Expect(locked==id);
    locked=0;
    const auto& bytes=storage[id];
    const auto size=bytes.size()-8;
    for (auto i=size;i<bytes.size();++i) Expect(bytes[i]==0xbd);
    std::printf("unmap%u/%08x ",id,geometry::Digest(bytes.data(),size));
    if (size<=192) Dump(bytes.data(),size);
}
static void Geometry(U id,bool bind) { std::printf("%c%u ",bind?'b':'u',id); }
static void Draw(U type,U first,U nv,U ni,U start,int base) {
    std::printf("draw%u/%u/%u/%u/%u/%d ",type,first,nv,ni,start,base);
}
static void BindTexture(U id,U stage) { std::printf("texture%u@%u ",id,stage); }
static void BindTarget(U id,U stage) { std::printf("target%u@%u ",id,stage); }
static void SetShader(int program) { std::printf("program%d ",program); }
static void SetSampler(U stage,U handle) { std::printf("sampler%u@%u ",handle,stage); }
static void ClearTextures() { std::printf("clear "); }
static void ClearTexture(U stage) { std::printf("clear%u ",stage); }
static void Summary(const char* name,int id,U nv,U ni) {
    std::printf("state[%s]%d/%u/%u\n",name,id,nv,ni);
}
constexpr U textures[][3]{
    {24,12,0},{64,60,2},{512,32,0},{112,520,2},{516,32,2},
    {508,508,0},{508,508,0},{508,508,0},{508,508,0},{508,508,0}
};
} // namespace render_test
