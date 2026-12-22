#include "meshmotion_fixture.h"
#include "../src/moho/UserMeshMotion.h"

namespace meshmotion {
using namespace Moho;
template<class T> T Load(const float* a) {
    T v;
    std::memcpy(&v,a,sizeof v);
    return v;
}
struct Native {
    static void Setup() {}
    static void Test(const Sample& s) {
        auto primary=RScmResource::Create("model.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(primary));
        auto scale=Load<gpg::Vector3>(s.scale3);
        auto expand=Load<gpg::Vector3>(s.expand);
        auto start=Load<VTransform>(s.start);
        auto end=Load<VTransform>(s.end);
        CAniPose pose(s.scale,primary);
        auto root=Load<VTransform>(s.root);
        pose.SetTransform(root);
        UserMeshAttachment a{root,s.skeleton?&pose:nullptr,s.Bone(int(pose.mBones.size())),
                             Load<VTransform>(s.offset),s.lock};

        SpatialTree tree;
        tree.Resize(128,128);
        SpatialTreeEntry entry;
        UserMeshMotion m;
        entry.Attach(tree,&m,0x800);
        auto set=[&](const VTransform& b) {
            m.SetTransforms(s.tick,start,b,*primary,scale,expand,&entry);
            Words(&m.Bounds(),24);
            gpg::fastvector_n<void*,4> hits;
            tree.Query(0x800,m.Bounds(),hits);
            Check(hits.size()==1 && hits[0]==&m);
        };
        auto sample=[&](unsigned tick,float fraction) {
            if (!m.Update(tick,fraction,*primary,scale,s.animated,s.attached?&a:nullptr)) {
                std::printf("- ");
                return;
            }
            Words(&m.Transform(),28);
            Words(&m.Box(),60);
            floats::Print(Bits(m.Radius()));
            auto expanded=m.ScaledBox(*primary,scale,expand);
            Words(&expanded,60);
        };
        set(end);
        sample(s.tick,s.fraction);
        sample(s.tick,.375f);
        sample(s.tick+1,s.fraction);
        sample(s.tick+1,0.f);
        sample(s.tick+2,.75f);
        set(end);
        sample(s.tick+3,1.f);
        set(root);
        sample(s.tick,.125f);
        sample(s.tick+4,.125f);
    }
};
} // namespace meshmotion

int main(int argc,char** argv) {
    return meshmotion::Run<meshmotion::Native>(argc,argv);
}
