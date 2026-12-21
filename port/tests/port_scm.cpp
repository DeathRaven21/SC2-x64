#include "scm_fixture.h"
#include "../src/moho/ScmResource.h"

namespace scmtest {
using namespace Moho;
struct Native {
    std::shared_ptr<RScmResource> mesh;
    static void Defaults() {
        auto first=DefaultSkel(),second=DefaultSkel();
        Check(first==second && first.use_count()==1 && second.use_count()==1);
        Check(std::get_deleter<void (*)(CAniSkel*)>(first));
        Check(first->FindBone("Root")==0 && first->FindBone("root")==-1);
        const auto& root=first->Bones().front();
        Check(first->Bones().size()==1 && root.parent==-1);
        Words(&root.local,28);
        Words(&root.bind,28);
        Words(&root.inverse,28);
        Words(&root.bounds,24);
        std::puts("");
    }
    bool Load(const std::string& name) {
        mesh=RScmResource::Create(name.c_str(),gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        if (!mesh) return false;
        Check(mesh->shared_from_this()==mesh && mesh->mName==name && mesh->Skeleton()->mName==name);
        return true;
    }
    void Summary() {
        const auto& h=mesh->Header();
        Check(!std::memcmp(&h,file.data(),sizeof h));
        Check(mesh->Skeleton()->Bones().size()==h.bones);
        Check(mesh->Skeleton()->WeightedBoneCount()==h.weightedBones);
        Words(&mesh->Bounds(),24);
        floats::Print(mesh->Size());
        for (auto value:{h.bones,h.weightedBones,h.indices,h.vertices,h.version,h.MaterialCount(),U(mesh->Influences())})
            floats::Print(value);
        for (auto index:mesh->UsedBones()) floats::Print(index);
        for (const auto& material:mesh->Materials()) Words(&material,sizeof material);
        Check(!std::memcmp(mesh->Indices(),file.data()+h.indexOffset,h.indices*2));
        auto names=mesh->BoneNames();
        for (U i=0;i<h.bones;++i) {
            Check(mesh->Skeleton()->Bones()[i].name==names[i]);
            auto b=mesh->Bone(i);
            Check(!std::memcmp(&b,file.data()+h.boneOffset+108*i,108));
        }
        for (U i=0;i<h.vertices;++i) {
            auto v=mesh->Vertex(i);
            Check(!std::memcmp(&v,file.data()+h.vertexOffset+68*i,68));
            auto weights=mesh->Weights(i);
            for (U j=0;j<4;++j)
                Check(weights[j]==(h.weightOffset ? uint8_t(file[h.weightOffset+i*4+j]) : (j ? 0 : 255)));
        }
    }
    int Find(const char* name) { return mesh->Skeleton()->FindBone(name); }
    void Bone(U i) {
        auto& b=mesh->Skeleton()->Bones()[i];
        std::printf("%s %d ",b.name.c_str(),Find(b.name.c_str()));
        floats::Print(b.parent);
        Words(&b.local,28);
        Words(&b.bind,28);
        Words(&b.inverse,28);
        Words(&b.bounds,24);
        Words(&b.sphere,16);
        floats::Print(b.relativeRadius);
    }
    std::vector<int> Children(int i) { return mesh->Skeleton()->Children(i); }
    void Drop() {
        auto skeleton=mesh->Skeleton();
        auto name=mesh->mName;
        mesh.reset();
        Check(skeleton->mName==name && skeleton->FindBone(skeleton->Bones()[0].name.c_str())>=0);
    }
};
static void Limits() {
    Native d;
    for (U index:{2,4,5,7,11,12,13}) {
        Generate(3);
        Put(file.data()+index*4,~0u);
        Check(!d.Load("truncated"));
    }
    Generate(3);
    Put(file.data()+Get(file.data()+8)+96,0);
    Check(!d.Load("cycle"));
    Generate(3);
    file[Get(file.data()+16)+64]=char(255);
    Check(!d.Load("index"));
}
} // namespace scmtest
int main(int argc,char** argv) {
    scmtest::Limits();
    scmtest::Native::Defaults();
    return scmtest::Cases<scmtest::Native>(argc,argv);
}
