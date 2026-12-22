#include "meshmaterial_fixture.h"
#include "MeshMaterial.h"
#include "GameSort.h"

namespace meshmaterial {
using namespace Moho;
struct Token final : ID3DTextureSheet {
    U id;
    explicit Token(U i):id(i) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Native {
    static void Setup() {}
    static void Copy(const Input& in) {
        std::shared_ptr<Token> textures[24];
        for (U i=0;i<24;++i) textures[i]=std::make_shared<Token>(i);
        std::vector<U> stages[6];
        ShaderStates states[6];
        {
            MeshMaterial source,dest;
            source.file=in.text[16];
            source.technique=in.text[17];
            source.state=in.text[19];
            source.setOrdinal=in.ordinal;
            source.blend=Blend();
            source.alpha=Alpha();
            source.animateUV=serial&2;
            source.mode=serial%4;
            source.firstIndex=serial;
            source.indexCount=serial+1;
            source.firstVertex=serial+2;
            source.vertexCount=serial+3;
            for (U i=0;i<serial%9;++i) source.defines.emplace_back(in.text[i],in.text[18]);
            for (U i=0;i<8;++i) {
                source.samplers[i]=Name(0,i);
                dest.samplers[i]=Name(1,i);
                source.textures[i]=textures[i];
                dest.textures[i]=textures[i+12];
            }
            for (U i=0;i<4;++i) {
                source.lighting[i]=textures[i+8];
                dest.lighting[i]=textures[i+20];
            }
            for (U i=0;i<6;++i) {
                auto& pass=source.passes[i];
                pass.programs[4]=int(serial+i);
                pass.bound=(i+serial)&1;
                pass.bindings[3]={stages+i,states+i};
            }
            dest.Assign(source);
            dest.Assign(dest);
            source.defines.clear();
            Field(dest.file.c_str()); Field(dest.technique.c_str()); Field(dest.state.c_str());
            for (auto& d:dest.defines) { Field(d.first.c_str()); Field(d.second.c_str()); }
            Flags(dest.blend,dest.alpha,dest.animateUV);
            Flags(dest.mode,dest.setOrdinal);
            Flags(dest.firstIndex,dest.indexCount); Flags(dest.firstVertex,dest.vertexCount);
            for (auto& name:dest.samplers) Field(name.c_str());
            for (auto& t:dest.textures) Value(static_cast<Token*>(t.get())->id);
            for (auto& t:dest.lighting) Value(static_cast<Token*>(t.get())->id);
            for (auto& t:textures) Value(U(t.use_count()));
            for (U i=0;i<6;++i) {
                auto& pass=dest.passes[i];
                Check(pass.bindings[3].stages==stages+i && pass.bindings[3].sampler==states+i);
                Flags(pass.programs[4],pass.bound);
            }
        }
        for (auto& t:textures) Check(t.use_count()==1);
    }
    static void Sort(Sample s) {
        MeshMaterialSet set;
        for (U i=0;i<s.n;++i) {
            auto& value=set.emplace_back(std::make_shared<MeshMaterial>());
            value->firstIndex=i;
            value->mode=s.Key(i);
        }
        SortMeshMaterials(set,s.budget);
        for (auto& value:set) {
            Check(value.use_count()==1);
            Value(value->firstIndex);
        }
        std::putchar(' ');
        detail::GameSorter<MeshMaterialSet::iterator,MeshMaterialOrder> sorter{};
        for (int i=int(s.n)/2;i-->0;) sorter.Sift(set.begin(),i,int(s.n),set[i]);
        sorter.PopHeap(set.begin(),set.end());
        for (auto& value:set) Value(value->firstIndex);
    }
};
} // namespace meshmaterial

int main(int argc,char** argv) { return meshmaterial::Run<meshmaterial::Native>(argc,argv); }
