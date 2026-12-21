#include "../src/moho/ShadowMap.h"
#include "../src/moho/ShaderPrograms.h"
#include "shadowmap_fixture.h"

namespace shadowmap {
using namespace Moho;
struct Native final : ShaderPrograms {
    unsigned recompiles=0;
    bool overrideState=false;
    Native() {
        mPresets.samplers["ShadowSampler"]={{6,2,0},{5,2,0}};
    }
    void Activate(Variant&) override { std::abort(); }
    bool Compile(Variant&,bool) override { std::abort(); }
    void Load() override { std::abort(); }
    void Recompile() override { ++recompiles; }
    void Sampling(const Matrix4& m,Vector4 depth,const std::array<Vector4,4>& offsets) {
        Print(m); Print(depth); Print(offsets);
    }
    void Clear(bool c,bool d,bool s,U rgba,float z,U mask) { shadowmap::Clear(c,d,s,rgba,z,mask); }
    void Viewport(U x,U y,U w,U h,float a,float b) { shadowmap::Viewport(x,y,w,h,a,b); }
    void Override(const char* name) {
        if (name && std::strcmp(name,"DepthOutState")) std::abort();
        overrideState=name!=nullptr;
    }
    void OrthoDepth(Vector4 v) { Print(v); }
    bool Casters(const Matrix4& m,U mask) {
        Print(m);Print(mask);Print(U(overrideState));
        return true;
    }
    void Draw(const Sample& test,unsigned level,bool empty) {
        gpg::gal::Head head;
        if (test.bits&1) head.depthFormats.push_back(3);
        if (test.bits&2) head.depthFormats.push_back(4);
        if (test.bits&4) head.depthFormats.push_back(6);
        if (test.bits&8) head.targetFormats.push_back(10);
        draw::shadow::MapLayout state;
        state.Select(head,int(level));
        state.Configure(*this);
        Target(state.color.width,state.color.height,state.color.format,state.color.asTexture);
        Target(state.depth.width,state.depth.height,state.depth.format,state.depth.asTexture);
        auto& q=state.quality;
        Quality(q.size,q.nearSpan,q.farSpan,q.bias,q.slope);
        Print(recompiles);
        Print(mPresets.samplers.at("ShadowSampler").front().value);
        for (auto& [key,entry]:mGlobals) {
            Constant(key.c_str(),entry.value.c_str());
            for (auto& tech:entry.techniques) std::printf("%s ",tech.c_str());
        }
        draw::shadow::Projection projection{test.camera,test.receiver,test.ortho,test.compare,{}};
        if (!state.Draw(*this,projection,empty) || overrideState) std::abort();
    }
};
} // namespace shadowmap

int main(int argc,char** argv) {
    return shadowmap::Exercise<shadowmap::Native>(argc>1 ? std::atoi(argv[1]) : 256);
}
