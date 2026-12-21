#include "sti_entity_support.h"
#include "../stientityinfo_fixture.h"

namespace stiinfo {
using sti32::Ref;
struct Constant { U id,blueprint,word; bool flag; };
struct Ornament {
    U mesh;
    float pose[7];
    U index0,index1;
    float f0,f1;
    bool b0,b1;
};
struct UV { float values[6]; U index; };
struct AnimationInfo { Ref animation; U track0,track1; float phase; bool enabled; };
struct Attributes { U words[8]; };
static_assert(sizeof(Constant)==16 && sizeof(Ornament)==52 && sizeof(UV)==28 && sizeof(AnimationInfo)==24);
struct Original : sti32::EntitySetup {
    Original() {
        Constant c{};
        Call(0x608d80,{P(&c)});
        Check(c.id==0xf0000000u && !c.blueprint && !c.word && c.flag);
    }
    void Save(FILE* f,U count) {
        auto resource=Animation();
        bvser32::Writer a(f);
        Bind(a);
        for (U i=0;i<count;++i) {
            auto v=Generate(i);
            Constant c{v.entity,v.blueprint ? P(entity):0,v.word,bool(v.flag)};
            Ornament o{};
            o.mesh=v.mesh ? P(mesh):0;
            std::memcpy(o.pose,v.pose,sizeof v.pose);
            o.index0=v.index0;
            o.index1=v.index1;
            o.f0=v.f0;
            o.f1=v.f1;
            o.b0=v.b0;
            o.b1=v.b1;
            UV uv{};
            std::memcpy(uv.values,v.uv,sizeof v.uv);
            uv.index=v.index;
            AnimationInfo anim{v.animation ? resource : Ref{},v.track0,v.track1,v.phase,v.enabled};
            void* records[]={&c,&v.attach,&o,&uv,&anim,&v.words};
            for (U j=0;j<6;++j) SaveRecord(i,j,a,records[j]);
            U owner[2]{};
            Check(Call(0x605060,{c.blueprint,P(&a)},{P(owner)})==P(&a));
            if (i%3==0) Check(Call(0x611070,{o.mesh,P(&a)},{P(owner)})==P(&a));
            else if (i%3==1) Check(Call(0x610620,{P(&o.mesh),P(&a)},{P(owner)})==P(&a));
            else Call(0x610b20,{P(&o.mesh),0,0,0,0,P(&a)},{P(owner)});
            if (i&1) Check(Call(0x610660,{P(&anim.animation),P(owner)},{P(&a)})==P(&a));
            else Call(0x610b60,{P(&anim.animation),P(owner),0,0,0,P(&a)});
            const U words[]{0x60d5f0,0x60e8f0,0x60f7d0};
            Call(words[i%3],{0,P(&a),P(&v.word)});
        }
        Call(0x5daf60,{P(&resource)});
    }
    void SaveRecord(U i,U j,bvser32::Writer& a,void* p) {
        U out=P(&a),obj=P(p);
        U byType[]{0,0x60d900,0x60d990,0x60da10,0x60dae0,0x610920};
        U direct[]{0,0x60e250,0x60e2c0,0x60e330,0x60e3a0,0x610d70};
        U offset=i%5==2 ? 0x1300:0;
        if (i%5==0) a.Write(types[j],p);
        else if (i%10==8 && j) Call(direct[j],{},{out,obj,0});
        else if (i%5==3 && j)
            Check(Call(byType[j],{0,0,0,0,0,out},{obj,0})==out);
        else if (i%5==1 || i%5==2) {
            switch (j) {
            case 0: Call(0x60d610+offset,{obj},{out}); break;
            case 1: Call(0x60d660+offset,{out,obj}); break;
            case 2: Call(0x60d680+offset,{obj},{out}); break;
            case 3: Call(0x60d6a0+offset,{0,0,0,0,out,obj}); break;
            case 4: Call(0x60d6c0+offset,{out,0,0,0,obj}); break;
            case 5: Call(0x60d750,{0,0,0,0,out,obj}); break;
            }
        } else Call(sti32::saves[j],{},{out,obj,0,0});
    }
    void Load(FILE* f,U count) {
        bvser32::Reader a(f);
        Bind(a);
        Ref saved{};
        for (U i=0;i<count;++i) {
            Values v{};
            Constant c{};
            Ornament o{};
            UV uv{};
            AnimationInfo anim{};
            void* records[]={&c,&v.attach,&o,&uv,&anim,&v.words};
            for (U j=0;j<6;++j) LoadRecord(i,j,a,records[j]);
            Check(!c.blueprint || c.blueprint==P(entity));
            Check(!o.mesh || o.mesh==P(mesh));
            U owner[2]{},bp=1,m=1,word=1;
            Check(Call(0x605000,{P(owner),0,0,0,P(&a),P(&bp)})==P(&a) && bp==c.blueprint);
            if (i%3==0) Check(Call(0x611010,{P(owner),0,0,0,P(&a),P(&m)})==P(&a));
            else if (i%3==1) Check(Call(0x610610,{P(owner),P(&a),0,0,0,P(&m)})==P(&a));
            else Call(0x610b10,{P(owner),0,0,0,P(&a),P(&m)});
            Check(m==o.mesh);
            Ref alias{},copy{};
            if (i&1) Check(Call(0x610650,{P(owner),P(&alias),0,0,P(&a)})==P(&a));
            else Call(0x610b50,{P(owner),P(&alias)},{P(&a)});
            for (auto* p:{&alias,&alias,&copy})
                Check(Call(0x60f790,{P(p),0,0,0,P(&copy)})==P(&copy));
            Check(copy.ptr==anim.animation.ptr && copy.control==anim.animation.control);
            Call(0x5daf60,{P(&copy)});
            Call(0x5daf60,{P(&alias)});
            const U words[]{0x60d5e0,0x60e8e0,0x60f7c0};
            Call(words[i%3],{0,P(&a),P(&word)});
            Check(word==c.word);
            v.entity=c.id;
            v.blueprint=bool(c.blueprint);
            v.word=c.word;
            v.flag=c.flag;
            v.mesh=bool(o.mesh);
            std::memcpy(v.pose,o.pose,sizeof v.pose);
            v.index0=o.index0;
            v.index1=o.index1;
            v.f0=o.f0;
            v.f1=o.f1;
            v.b0=o.b0;
            v.b1=o.b1;
            std::memcpy(v.uv,uv.values,sizeof v.uv);
            v.index=uv.index;
            v.animation=bool(anim.animation.ptr);
            v.track0=anim.track0;
            v.track1=anim.track1;
            v.phase=anim.phase;
            v.enabled=anim.enabled;
            if (anim.animation.ptr) {
                if (!saved.ptr) saved=anim.animation;
                Check(saved.ptr==anim.animation.ptr && saved.control==anim.animation.control);
            }
            Call(0x5daf60,{P(&anim.animation)});
            Validate(i,v);
        }
    }
    void LoadRecord(U i,U j,bvser32::Reader& a,void* p) {
        U in=P(&a),obj=P(p);
        U byType[]{0,0x60d8c0,0x60d940,0x60d9d0,0x60da50,0x610790};
        U direct[]{0,0x60e220,0x60e290,0x60e300,0x60e370,0x610d40};
        U offset=i%5==2 ? 0x1300:0;
        if (i%5==0) a.Read(types[j],p);
        else if (i%10==8 && j) Call(direct[j],{0,0,0,0,in},{obj,0});
        else if (i%5==3 && j)
            Check(Call(byType[j],{in},{obj,0})==in);
        else if (i%5==1 || i%5==2) {
            switch (j) {
            case 0: Call(0x60d600+offset,{obj},{in}); break;
            case 1: Call(0x60d620+offset,{0,0,0,0,in},{obj}); break;
            case 2: Call(0x60d670+offset,{in,obj}); break;
            case 3: Call(0x60d690+offset,{obj,0,0,0,in}); break;
            case 4: Call(0x60d6b0+offset,{obj,0,0,0,in}); break;
            case 5: Call(0x60d6d0,{obj,0,0,0,in}); break;
            }
        } else if (i%5==4 && j==1) Call(0x60f900,{0,0,0,0,in},{obj});
        else Call(sti32::loads[j],{},{in,obj,0,0});
    }
};
} // namespace stiinfo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<stiinfo::Original>(argc>1 ? std::atoi(argv[1]) : 256,"stientityinfo32.tmp");
}
