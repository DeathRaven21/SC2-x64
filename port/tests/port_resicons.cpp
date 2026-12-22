#include "../src/moho/ResourceIcons.h"
#include "../src/moho/Camera.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/SimResources.h"
#include "resicons_fixture.h"

namespace resicons {
using namespace Moho;
template<class T,unsigned N>
static void Buffer() {
    gpg::fastvector_n<T,N> values;
    if (!values.empty() || values.capacity()!=N || values.begin()!=values.mInline) std::abort();
    T items[N+1]{};
    values.InsertRange(values.begin(),items,items+N+1);
    if (values.size()!=N+1 || values.begin()==values.mInline) std::abort();
    for (unsigned j=0;j<=N;++j)
        if (&values[j]!=values.begin()+j) std::abort();
}
static void TestBuffers() {
    Buffer<draw::Point2,64>();
    Buffer<draw::Point2,16>();
    Buffer<ResourceDeposit,64>();
}
struct Target final : draw::ResourceIconTarget,PrimitiveBatch {
    const Sample& s;
    explicit Target(const Sample& s) : s(s) {}
    PrimitiveBatch& Queue() override { return *this; }
    void Select(const char* name) override { std::printf("%s ",name); }
    bool Bind(const char* name,U border,U& w,U& h) override {
        if (!s.Load(name,border,w,h)) return false;
        Print(w);Print(h);
        return true;
    }
    void SetTime(float value) override { Print(value); }
    void Submit() override {
        geometry::Trace(mTopology,mVertices.data(),unsigned(mVertices.size()),mIndices.data(),
                        unsigned(mIndices.size()),&mView,&mProjection,mTransformsChanged);
    }
};
void Native(const Field& field,const Sample& s) {
    draw::Camera camera;
    camera.size={s.w,s.h};
    camera.matrices.viewProjection=s.vp;
    camera.scaled=s.lod;
    for (U j=0;j<6;++j) camera.world.planes[j]=s.planes[j];
    camera.world.Rebuild();
    CSimResources resources;
    for (U i=0;i<s.count;++i) resources.Add(EResourceType(s.items[i].type),s.items[i].bounds);
    Target target(s);
    auto submitted=draw::DrawResourceIcons(target,camera,resources,{field.heights,edge,edge},
                                            s.playable,float(s.time)/1024,{s.enabled,s.distance,s.scale});
    if (s.fullCoverage && submitted!=s.count) std::abort();
}
} // namespace resicons

int main(int argc,char** argv) {
    resicons::TestBuffers();
    return resicons::Run(argc,argv,resicons::Native);
}
