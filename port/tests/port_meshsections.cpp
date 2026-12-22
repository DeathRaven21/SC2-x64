#include "meshsections_native.h"
#include "MeshSections.h"

namespace meshsections {
using namespace Moho;

struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U index):id(index) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
    bool IsReady() const override { return Ready(id); }
};
struct Format {
    U value;
    U Type() const { return value; }
};
struct Commands {
    const Case& sample;
    const MeshMaterialSets& sets;
    bool depth;
    Format formats[2]{{sample.type[0]},{sample.type[1]}};
    bool Begin(const MeshMaterialSet& set) {
        meshsections::Begin(U(&set-sets.data()),sample.items,sample.animated,sample.items?sample.step:1);
        Indices(27);
        Pack(sample.items,depth?0:sample.lights);
        return sample.Packed()!=0;
    }
    const Format* Layout(bool uv) const { return formats+U(uv); }
    bool SetLayout(const Format* format) {
        meshsections::Layout(format->Type());
        return true;
    }
    bool Apply(MeshMaterial& material,U type) {
        meshsections::Apply(material.setOrdinal,sample.animated?sample.skin:0,depth?0:sample.lights,
            type,!depth && sample.shadow,depth && sample.fog,depth);
        return true;
    }
    void Draw(const MeshMaterial& m,U stream) {
        meshsections::Draw(sample.Packed(),sample.animated,m.firstIndex,m.indexCount,
            m.firstVertex,m.vertexCount,stream);
    }
};
struct Native {
    static void Setup() { CheckSubmission(); }
    void Test(const Case& c) {
        MeshMaterialSets sets(c.sets);
        for (U i=0;i<c.sets;++i) {
            for (U j=0;j<c.Parts(i);++j) {
                Part p(i,j);
                auto m=std::make_shared<MeshMaterial>();
                m->setOrdinal=int(p.id);
                m->firstIndex=p.firstIndex;
                m->indexCount=p.indices;
                m->firstVertex=p.firstVertex;
                m->vertexCount=p.vertices;
                m->textures[0]=std::make_shared<Sheet>(p.id);
                m->mode=p.mode;
                m->blend=p.blend;
                m->animateUV=p.uv;
                sets[i].push_back(std::move(m));
            }
        }
        for (bool depth:{false,true}) {
            Commands commands{c,sets,depth};
            Check(draw::DrawMeshSections(sets,c.requested,depth,-1,commands));
        }
    }
};
} // namespace meshsections

int main(int argc,char** argv) {
    return meshsections::Run<meshsections::Native>(argc,argv);
}
