#include "sti_entity_support.h"
#include "unit_runtime.h"
#include "blueprint_types.h"
#include "../shieldtypes_fixture.h"

namespace shieldtypes {
using namespace bvser32;
struct Panel {
    float rotation[4];
    U mesh,id,tick;
    bool active;
};
static_assert(sizeof(Panel)==32);

struct Original : sti32::EntitySetup {
    U panel,vector,index;
    Original() {
        Call(0x1066240);
        unit32::RegisterUnits(false,true,false);
        for (U f:{0x1080f40,0x1080f60,0x1080f80,0x1081120,0xb661b0}) Call(f);
        U type=bptest::Describe(0x155d0d4,0x370);
        panel=bptest::Describe(0x155f130,32);
        vector=bptest::Describe(0x155f14c,16);
        index=Call(Slot(vector,6),{0,vector});
        Check(type==Call(0x8a8100) && panel==Call(0x8abd70));
        U proxy[0x370/4]{0x138416c};
        proxy[0x34/4]=0x1384224;
        bptest::CheckObject(P(proxy),type);
        Check(Call(0x8a8120,{0,P(proxy)})==type);
        Release(type,0x8a82e0);
        Release(panel,0x8a8440);
        bptest::ReleaseType(vector);
        U init[25]{};
        Call(0x8a8320,{P(init)});
        Check(init[3]==1);
        for (U f:{0x8a8480,0x8abbd0,0x8abbe0,0x8abbf0}) Call(f,{P(init)});
        Check(!std::memcmp(init+18,reinterpret_cast<void*>(panel+0x48),24));
        U ref[2]{},copy[2]{},placed[2]{};
        Call(Word(panel+0x48),{},{P(ref)});
        auto* p=reinterpret_cast<Panel*>(ref[0]);
        Check(ref[1]==panel && p && !p->mesh && !p->id && !p->tick && !p->active);
        Set(*p,{3,1});
        Call(Word(panel+0x4c),{},{P(copy),P(ref)});
        Expect(*reinterpret_cast<Panel*>(copy[0]),{3,1});
        Panel local{};
        Call(Word(panel+0x54),{},{P(placed),P(&local)});
        Check(placed[0]==P(&local) && placed[1]==panel);
        Call(Word(panel+0x5c),{},{P(&local)});
        Call(Word(panel+0x58),{},{P(placed),P(&local),P(copy)});
        Check(placed[0]==P(&local) && placed[1]==panel);
        Expect(local,{3,1});
        Call(Word(panel+0x5c),{},{P(&local)});
        Call(0x8ab8b0,{P(&local),copy[0]});
        Expect(local,{3,1});
        Call(0x8ac950,{P(&local),copy[0]});
        Check(Call(0x8ac430,{P(copy)})==copy[0]);
        Expect(local,{3,1});
        for (U p:{copy[0],ref[0]}) Call(Word(panel+0x50),{},{p});
        Check(Call(0x8ad1a0,{},{P(meshRef)})==P(mesh));
        Check(Call(0x8ad1e0,{P(meshRef)})==P(mesh));
    }
    static void Release(U t,U destroy) {
        bptest::ReleaseType(t);
        U data[26]{};
        Call(0xb5cb00,{0,P(data)});
        data[0]=Word(t);
        Call(Slot(t,9),{0,P(data)});
        Call(destroy,{0,0,0,0,P(data)});
        Check(data[0]==0x131f4a4 && !data[15] && !data[11]);
    }
    ~Original() {
        Call(0x10b2e00);
        Check(Call(0x8ab730)==0x18e6114);
        Call(0xb661b0);
        Check(Word(panel+0x1c)==0x8a93a0 && Word(panel+0x14)==0x8a93b0);
        for (U f:{0x10b2ec0,0x10b2ef0,0x10b2e00,0x10b2da0,0x10b2d40}) Call(f);
    }
    void Set(Panel& p,const Sample& v) {
        std::memcpy(p.rotation,v.rotation,sizeof v.rotation);
        p.mesh=v.mesh?P(mesh):0;
        p.id=v.ornament;p.tick=v.tick;p.active=v.active;
    }
    void Expect(const Panel& p,const Sample& v) const {
        Check(!p.mesh || p.mesh==P(mesh));
        v.Expect(&p.rotation,p.id,p.tick,p.active,p.mesh!=0);
    }
    Panel& At(U v,U i) {
        U ref[2]{};
        Check(Call(Slot(index,0),{0,index},{P(ref),v,i})==P(ref));
        Check(ref[0]==Word(v)+sizeof(Panel)*i && ref[1]==panel);
        return *reinterpret_cast<Panel*>(ref[0]);
    }
    void Save(FILE* f,U count) {
        Writer a(f);
        Bind(a);
        U raw[12]{},v=P(raw);
        Call(0x8ab430,{v});
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            Call(Slot(index,2),{0,index},{v,Count(i)});
            for (U j=0;j<Count(i);++j) Set(At(v,j),{i,j});
            a.Write(vector,raw);
            Panel single{};
            Set(single,{i,42});
            if (i%3==0) a.Write(panel,&single);
            else Call(i%3==1?0x8ac170:0x8ac5f0,{P(&single)},{P(&a)});
            U owner[2]{};
            if (i%3==0) Check(Call(0x8ad170,{P(owner),single.mesh},{P(&a)})==P(&a));
            else if (i%3==1) Check(Call(0x8ace90,{P(&single.mesh),P(owner)},{P(&a)})==P(&a));
            else Call(0x8acfd0,{P(&single.mesh),P(owner),0,0,0,P(&a)});
        }
        Call(0x8ab450,{0,0,0,0,v});
    }
    void Load(FILE* f,U count) {
        Reader a(f);
        Bind(a);
        U raw[12]{},v=P(raw);
        Call(0x8ab430,{v});
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            a.Read(vector,raw);
            Check(Call(Slot(index,1),{0,index},{v})==Count(i));
            bptest::Lexical(vector,v);
            for (U j=0;j<Count(i);++j) Expect(At(v,j),{i,j});
            Panel single{};
            if (i%3==0) a.Read(panel,&single);
            else Call(i%3==1?0x8ac160:0x8ac5e0,{P(&single)},{P(&a)});
            Expect(single,{i,42});
            U owner[2]{},value=P(mesh);
            if (i%3==0) Check(Call(0x8ad110,{P(owner),0,0,0,P(&a),P(&value)})==P(&a));
            else if (i%3==1) Check(Call(0x8ace80,{P(owner),P(&a),0,0,0,P(&value)})==P(&a));
            else Call(0x8acfc0,{P(owner),0,0,0,P(&a),P(&value)});
            Check(value==single.mesh);
        }
        Call(0x8ab450,{0,0,0,0,v});
    }
};
} // namespace shieldtypes

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<shieldtypes::Original>(argc>1 ? std::atoi(argv[1]) : 512,"shieldtypes32.tmp");
}
