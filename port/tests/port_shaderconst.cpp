#include "shaderconst_fixture.h"
#include "../src/moho/ShaderConstants.h"
using namespace Moho;

namespace shaderconst {

void Test(const Case& t) {
    ShaderConstants constants;
    static_assert(numNames==unsigned(ShaderSemantic::Count));
    for (unsigned i=0;i<4;++i) {
        auto e=std::make_unique<ShaderConstant>();
        e->index=int(i);
        e->desc.RegisterIndex=t.reg[i];
        e->table=tables+i;
        e->handle=handles+i;
        constants.entries.push_back(std::move(e));
    }

    auto snapshot=[&]() {
        for (unsigned i=0;i<numNames;++i)
            Slot(i,constants.slots[i].vertex,constants.slots[i].pixel);
        std::printf("|");
    };
    auto install=[&](unsigned mask,unsigned first) {
        constants.vertex.clear();
        constants.pixel.clear();
        if (mask&1) constants.vertex[t.key]=constants.entries[first].get();
        if (mask&2) constants.pixel[t.key]=constants.entries[first+1].get();
    };
    ShaderIndices lookup;
    install(t.mask,0);
    constants.Bind(t.key.c_str());
    snapshot();
    constants.Bind(t.name.c_str());
    snapshot();
    constants.Bind(lookup,t.lookup.c_str());
    Pair(lookup.vertex,lookup.pixel);
    install(3,2);
    constants.Bind(t.name.c_str());
    snapshot();
    constants.Bind(lookup,t.name.c_str());
    Pair(lookup.vertex,lookup.pixel);

    ShaderIndices pair{t.mask&1 ? 0 : -1,t.mask&2 ? 3 : -1};
    for (auto semantic:{ShaderSemantic::Time,ShaderSemantic::ViewProj,ShaderSemantic::Matrices})
        constants.slots[unsigned(semantic)]=pair;
    gpg::Vector4 vectors[3];
    gpg::Matrix4 matrices[3];
    std::memcpy(vectors,t.values,sizeof vectors);
    std::memcpy(matrices,t.values,sizeof matrices);
    constants.SetBool(&device,pair,t.flag);
    constants.SetInt(&device,pair,t.value);
    constants.SetTime(&device,t.values[0]);
    constants.SetVector2(&device,pair,t.values[0],t.values[1]);
    constants.SetVector3(&device,pair,{t.values[0],t.values[1],t.values[2]});
    constants.SetVector(&device,pair,vectors[0]);
    constants.SetVector(&device,pair,vectors[1]);
    constants.SetVectorArray(&device,pair,vectors,t.count);
    constants.SetMatrices(&device,t.values,t.regs);
    constants.SetViewProjection(&device,matrices[0]);
    constants.SetMatrixArray(&device,pair,matrices,t.count);
    constants.SetMatrixTransposeArray(&device,pair,matrices,t.count);
    const unsigned before=releases;
    constants.entries.clear();
    Check(releases==before+4);
    constants.SetTime(&device,t.values[0]); // guard stale indices
    constants.SetMatrices(nullptr,t.values,t.regs);
}
}
int main(int argc,char** argv) {
    shaderconst::Check(!ShaderConstants::Device());
    return shaderconst::Run(argc,argv);
}
