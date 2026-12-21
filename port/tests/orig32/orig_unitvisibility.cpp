#include "spatialquery.h"
#include "frustum.h"
#include "../unitvisibility_fixture.h"
#include <cstddef>

namespace unitvisibility {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
struct View {
    char prefix[0x13c]{};
    gpg::Vector3 z;
    char pad[0x360-0x148]{};
    planes32::Frustum world;
    float lod=0;
    gpg::Vector4 width{},scaled{};
};
static_assert(offsetof(View,scaled)==0x534);
struct Original {
    static void Test(const Sample& s) {
        View camera;
        auto& f=camera.world;
        f.planes.InsertRange(f.planes.mStart,s.clip,s.clip+s.planes);
        f.Rebuild();
        camera.z={-s.direction.x,-s.direction.y,-s.direction.z};
        camera.scaled=s.scaled;
        U manager[128]{},*db=manager+0xfc/4;
        Check(Call(0x532a30,{},{P(db)})==P(db));
        Call(0x532bf0,{0,128,0,0,P(db)},{128});
        for (U p=db[1];p!=db[2];p+=4) if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
        U source[40]{},model[16]{},bp[36]{},level[16]{},lod=P(level),entity[128]{},definition[100]{};
        float bounds[]={-2,-1,-1.5f,2,1,1.5f,4.8f};
        std::memcpy(source+0x34/4,bounds,sizeof bounds);
        level[1]=1;
        level[2]=Bits(s.cutoff);
        level[0x24/4]=P(source);
        reinterpret_cast<unsigned char*>(bp)[0x7e]=s.reflect;
        model[0x20/4]=P(bp);
        model[0x30/4]=P(&lod);
        model[0x34/4]=P(&lod)+4;
        entity[0x1ac/4]=P(definition);
        U n=U(s.models.size());
        std::vector<std::array<U,128>> actors(n);
        std::vector<U> entries(10*(n+1)),groups(2*(n+1));
        U* m=manager+4*s.pass;
        m[0xa0/4]=m[0xa4/4]=P(entries.data());
        m[0xa8/4]=P(entries.data()+10*n);
        m[0xd0/4]=m[0xd4/4]=P(groups.data());
        m[0xd8/4]=P(groups.data()+2*n);
        Word(0x18ca55c)=Word(0x18c98b0)=Bits(1);
        Word(0x18ca560)=Word(0x18c98b4)=trial+1;
        Word(0x152695c)=~0u;
        for (U i=0;i<n;++i) {
            const auto& info=s.models[i];
            U* p=actors[i].data();
            p[0]=i;
            p[0x20/4]=P(model);
            float scale[3]={info.scale,info.scale,info.scale};
            Call(0x9e0a20,{P(scale),P(p)});
            Call(0x9e0a40,{P(p),info.color},{7});
            for (U j=0;j<3;++j) p[0x44/4+j]=Bits(1.f);
            p[0x9c/4]=info.hidden;
            p[0xc8/4]=0x100;
            Call(0x532710,{P(p+4)},{P(db),P(p),0x800});
            Call(0x5327a0,{0,0,0,0,0,0,Bits(s.cutoff>0?s.cutoff+20.f:-1.f)},{P(p+4)});
            Call(0x9e0a90,{P(p)},{P(info.start),P(info.end)});
            entity[0x2c/4]=P(p);
            std::memcpy(definition+0x14c/4,&info.cull,12);
            Call(0xaac2b0,{P(entity)});
            Check(!std::memcmp(p+0x44/4,&info.cull,12));
        }
        auto query=[&] {
            tree::Out<U> out;
            U count=Call(0x534fe0,{0,0,0,0,0,P(&f)},{P(db),0xf00,P(&s.direction),P(&s.scaled),P(&out)});
            Check(count==U(out.last-out.first));
            for (auto* i=out.first;i<out.last;++i) std::printf(" %u",Word(*i));
        };
        query();
        std::printf(" groups");
        Call(0x9e1c40,{0,0,0,0,P(manager)},{P(&camera),P(&s.scaled),s.pass,0});
        Check(manager[0x88/4]==trial+1 && manager[0x8c/4]==Bits(1.f));
        U passed=0;
        for (U g=m[0xd0/4];g!=m[0xd4/4];g+=8) {
            auto* p=tree::Ptr(Word(g));
            U size=(Word(g+4)-Word(g))/40;
            Check(size && size<=n && p==entries.data()+10*passed);
            std::printf(" %u/%d/%u",p[6],int(p[8]),size);
            for (U i=0;i<size;++i,p+=10) std::printf(":%u",Word(p[9]));
            passed+=size;
        }
        Check(passed==manager[0x90/4+s.pass]);
        Call(0x9e21a0,{},{P(manager),s.pass});
        for (U i=0;i<n;i+=2) Call(0x5328a0,{P(actors[i].data()+4)});
        std::printf(" remove");
        query();
        for (U i=1;i<n;i+=2) Call(0x5328a0,{P(actors[i].data()+4)});
        Call(0x532ae0,{},{P(db)});
    }
};
} // namespace unitvisibility

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return unitvisibility::Run<unitvisibility::Original>(argc,argv);
}
