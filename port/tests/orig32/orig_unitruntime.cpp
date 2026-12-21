#include "blueprint_types.h"
#include "taskcounts.h"
#include "unit_runtime.h"
#include "../unitruntime_fixture.h"

namespace runtime {
using namespace bvser32;
static U unit,entity,uw,ew;
struct Link { U owner=0,next=0; };

struct Original {
    unit32::Unit units[2];
    unit32::Entity plain;
    Link u[6],e[6],iface;
    U owned[2]{units[0].Obj(),units[1].Obj()};
    U sim[0x930/4]{},bp[0x300/4]{},rng[625]{},bones[9*7]{};
    Original() {
        for (auto& x:units) {
            Call(0x795830,{x.Obj()});
            Call(0x4fb060,{},{x.Entity()});
            Word(x.Obj())=0x13759e4;
            unit32::SetupEntity(x.Entity(),true);
        }
    }
    static void Init() {
        Redirect();
        taskcounts32::Prepare();
        unit32::RegisterUnits();
        Call(0xb661b0);
        entity=bptest::Describe(0x1543018,0x2c8);
        unit=bptest::Describe(0x1541984,0x9b8);
        ew=bptest::Describe(0x15430ac,8);
        uw=bptest::Describe(0x153fe38,8);
        Check(Word(Word(unit+0x3c)+8)==0x1b4 && Word(Word(entity+0x3c)+8)==0x1ac);
        for (U t:{ew,uw}) {
            Check(Call(Slot(t,6),{0,t})==t+0x64);
            Check(Call(Slot(t,7),{0,t})==t+0x64);
        }
    }
    static void Finish() {
        for (U t:{uw,ew,unit,entity}) bptest::ReleaseType(t);
        Check(!taskcounts32::Count(0x4fbff0));
    }
    void Fields(const Input& v) {
        auto p=owned[0];
        auto base=units[0].Entity();
        U ref[2]{};
        Call(Slot(base,1),{0,base},{P(ref)});
        Check(ref[0]==p && ref[1]==unit && Call(Slot(base,0),{0,base})==unit);
        for (auto pair:{std::pair<U,U>{entity,8},{Lookup(0x151d250),0x3c},{Lookup(0x153b8e8),0}}) {
            U result[2]{};
            Call(0xb5ca20,{},{P(result),P(ref),pair.first});
            Check(result[0]==p+pair.second && result[1]==pair.first);
        }
        bptest::CheckObject(plain.Obj(),entity);
        Check(!Call(Slot(plain.Obj(),5),{0,plain.Obj()}) && Call(Slot(base,5),{0,base})==p);
        Check(Call(0x794720,{0,p})==p+0x690 && Call(0x794710,{0,p})==p+0x690);
        Call(0x5e45f0,{P(&iface),p});
        Word(p+0x198)=v.id;
        Word(p+0x19c)=P(bp);
        *reinterpret_cast<unsigned char*>(p+0x18d)=bool(v.flags&1);
        *reinterpret_cast<unsigned char*>(p+0x1a9)=bool(v.flags&2);
        std::memcpy(reinterpret_cast<void*>(p+0xa0),v.pose,28);
        std::memcpy(reinterpret_cast<void*>(p+0x318),v.mask,8);
        Check(Call(0x79ba70,{0,p})==P(bp));
        U id=0;
        Check(Call(0x794740,{0,p},{P(&id)})==P(&id));
        Show(id); Show(Call(0x7947b0,{0,p})&255); Show(Call(0x7947c0,{0,p})&255);
        U pose[7],position[3];
        std::memcpy(pose,reinterpret_cast<void*>(Call(0x794760,{0,p})),28);
        std::memcpy(position,reinterpret_cast<void*>(Call(0x794750,{0,p})),12);
        floats::Print(pose); floats::Print(position);
        for (int j=-2;j<=68;++j) std::putchar(Call(0x794950,{0,p},{U(j)})?'1':'0');
        for (int j:{-256,-191,256,267,513}) std::putchar(Call(0x794950,{0,p},{U(j)})?'1':'0');
        Word(P(bp)+0x2c8)=P(bones);
        Word(P(bp)+0x2cc)=P(bones)+v.count*28;
        Word(p+0x1ac)=P(sim);
        Word(P(sim)+0x924)=P(rng);
        Call(0x411580,{v.seed,0,P(rng)});
        for (int j=0;j<12;++j) {
            U result=U(-9);
            Check((Call(0x79e5d0,{0,0,0,0,0,p},{P(&result)})&255)==1);
            Show(result);
        }
        Show(Call(0x4114a0,{0,0,P(rng)}));
    }
    void Point(U i,U id) {
        U p=id ? owned[id-1]:0;
        Link source,copy,assigned;
        Call(0x6307b0,{P(&source),p});
        Call(0x6307e0,{P(&copy),P(&source)});
        Call(0x630820,{P(&assigned),0,P(&copy)});
        U target=Call(0x6308b0,{P(&assigned)});
        Check(target==p);
        Call(0x630860,{P(u+i),0,0,0,target});
        Call(0x664000,{P(e+i),p?p+8:0});
        for (auto* item:{&assigned,&copy,&source}) Call(0x630800,{0,P(item)});
    }
    void Trace() {
        Check(Call(0x5e45e0,{P(&iface)})==owned[0]);
        for (U j=0;j<6;++j) {
            U p=Call(0x6308c0,{P(u+j)});
            Check(e[j].owner==(p?p+12:0));
            Show(!p?0:p==owned[0]?1:2);
            auto trace=[&](U t,U slot,U stat) {
                U api=t+0x64,ref[2]{};
                Call(Slot(api,0),{0,api},{P(ref),slot,U(-1)});
                Check(ref[0]==p && ref[1]==(p?unit:stat));
                Check(Call(Slot(api,1),{0,api},{slot})==bool(p));
                U w[]{slot,t};
                reftest::Text s{};
                Call(Slot(t,4),{0,t},{P(&s),P(w)});
                Lexical(bptest::Name(stat),std::string(reftest::Data(s),s.size),reinterpret_cast<void*>(p));
                Call(0x4034a0,{0,P(&s)});
            };
            trace(uw,P(u+j),unit);
            trace(ew,P(e+j),entity);
        }
        for (U p:owned) {
            std::putchar('/');
            for (U a=p?Word(p+4):0;a;a=Word(a+4)) Show(a==P(&iface)?6:(a-P(u))/8);
            std::putchar('/');
            for (U a=p?Word(p+12):0;a;a=Word(a+4)) Show((a-P(e))/8);
        }
    }
    void Save(FILE* file) {
        Writer w(file);
        for (U p:owned) {
            U ref[]{p,unit};
            Call(0xb67050,{P(ref),0,0,0,0,P(&w)});
        }
        for (U j=0;j<6;++j) { w.Write(uw,u+j); w.Write(ew,e+j); }
    }
    void Load(FILE* file) {
        Reader r(file);
        for (U p:owned) {
            U ref[]{p,unit};
            Call(0xb668c0,{0,0,0,0,0,P(&r)},{P(ref)});
        }
        for (U j=0;j<6;++j) { r.Read(uw,u+j); r.Read(ew,e+j); }
    }
    void Destroy(U id) {
        // Release the two initialized bases independently. The rest of the
        // live unit and its full simulation teardown are outside this fixture.
        Call(0x4fb400,{},{owned[id]+8});
        Call(0x795840,{0,owned[id]});
        owned[id]=0;
    }
};
} // namespace runtime

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return runtime::Cases<runtime::Original>(argc>1?std::atoi(argv[1]):256,"unitruntime32.tmp");
}
