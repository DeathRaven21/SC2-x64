#include "anipose.h"
#include "unit_runtime.h"
#include "../entitypose_fixture.h"

namespace entitypose {
using namespace pose32;
struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x1098220);
        RegisterTypes();
    }
    static void Finish() { UnregisterTypes(); }
    struct Resource : scm32::Resource {
        explicit Resource(const std::string& path) { Check(Load(path)); }
        ~Resource() { Drop(); }
    };
    Resource mesh;
    Pose pose;
    unit32::Entity child;
    unit32::Unit parent;
    U bp[0x300/4]{};
    struct Name { U words[7]{}; };
    std::vector<Name> names;
    Original(const std::string& path,const Sample& s) : mesh(path),pose(mesh,s.scale[0]) {
        Call(0x5ee810,{P(&s.world)},{pose.p});
        Word(P(bp)+0xb4)=floats::Bits(s.height);
        std::memcpy(reinterpret_cast<void*>(P(bp)+0xd0),s.center,12);
        Word(parent.Obj()+0x82c)=P(&pose.p);
        for (U e:{child.Obj(),parent.Entity()}) {
            Word(e+0x194)=P(bp);
            Word(e+0x70)=mesh.mesh;
            std::memcpy(reinterpret_cast<void*>(e+0x7c),s.scale,12);
            std::memcpy(reinterpret_cast<void*>(e+0x98),&s.world,28);
            std::memcpy(reinterpret_cast<void*>(e+0x1ac),&s.offset,28);
            std::memcpy(reinterpret_cast<void*>(e+0x1fc),&s.offset,28);
        }
        Call(0x664000,{child.Obj()+0x1ec,parent.Entity()});
        names.resize(Get(file.data()+44));
        Word(P(bp)+0x2c8)=P(names.data());
        Word(P(bp)+0x2cc)=P(names.data()+names.size());
        for (U i=0;i<names.size();++i) {
            auto& n=names[i].words;
            n[1]=Call(0x5f0340,{pose.p,i});
            Check(n[1]);
            n[5]=std::strlen(reinterpret_cast<const char*>(n[1]));
            n[6]=n[5]+16;
        }
    }
    void Water(U seed,float surface,bool enabled,bool known,bool empty) {
        U sim[0x930/4]{},map[0x1540/4]{},rng[625]{},blip[0x320/4]{},target[8]{};
        U b=P(blip);
        Word(b)=0x136715c;
        Word(b+0x1a4)=Word(parent.Obj()+0x1ac)=P(sim);
        Word(b+0xac)=Word(parent.Entity()+0xac);
        Word(P(sim)+0x8d0)=P(map);
        Word(P(sim)+0x924)=P(rng);
        Word(P(map)+0x1534)=enabled;
        Word(P(map)+0x1538)=floats::Bits(surface);
        Call(0x411580,{seed,0,P(rng)});
        if (known) Call(0x630860,{b+0x2cc,0,0,0,parent.Obj()});
        auto& end=Word(P(bp)+0x2cc);
        U oldEnd=end;
        if (empty) end=Word(P(bp)+0x2c8);
        for (bool above:{true,false}) {
            U bone=42;
            Emit(Call(above?0x79e640:0x79e810,{},{parent.Obj(),P(&bone)})&255);
            Emit(bone);
            bone=42;
            Emit(Call(above?0x67bfc0:0x67c040,{0,b,P(&bone)})&255);
            Emit(bone);
            for (U e:{parent.Entity(),b,child.Obj(),0u}) {
                Call(0x664000,{P(target+1),e});
                target[6]=42;
                Call(above?0x6a0ef0:0x6a0f50,{P(target)});
                Emit(target[6]);
            }
            Emit(Call(0x4114a0,{0,0,P(rng)}));
        }
        end=oldEnd;
        Call(0x630800,{0,b+0x2cc});
        Word(parent.Obj()+0x1ac)=0;
    }
    void Limit(int n) { Word(pose.p+0x80)=n; }
    void Query(int bone,int count) {
        Word(child.Obj()+0x1f8)=bone;
        Word(child.Obj()+0x1f4)=bone<0 ? bone : count-1-bone;
        U out[7]{};
        for (U e:{child.Obj(),parent.Entity()}) {
            for (U k:{22,21}) {
                Check(Call(Slot(e,k),{0,e},{P(out),U(bone)})==P(out));
                Emit(out,7);
            }
        }
        Check(Call(0x760640,{P(out),0,0,0,child.Obj()})==P(out));
        Emit(out,7);
        if (bone>=0 && bone<count) {
            Emit(Call(0x75e7d0,{child.Obj(),0,0,0,names[bone].words[1]}));
            Check(Call(0x79e9c0,{U(bone),0,0,0,0,P(out)},{parent.Obj()})==P(out));
            Emit(out,3);
        }
    }
};
} // namespace entitypose
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using Driver=entitypose::Original;
    return posetest::RunMeshes<Driver>(argc,argv,entitypose::Compare<Driver>);
}
