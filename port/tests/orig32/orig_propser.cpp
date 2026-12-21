#include "unit_archive.h"
#include "entity_db_archive.h"
#include "taskcounts.h"
#include "../propser_fixture.h"
#include <vector>

namespace entityser {
using namespace bvser32;
struct Original : unitarchive32::World {
    U propBP[0x1ec/4]{0x13548ac};
    U dbType=Lookup(0x154e340),bpType=Lookup(0x1537a78);
    U priority=bptest::Describe(0x15586d4,8),prop=bptest::Describe(0x15586fc,0x2f0);
    std::vector<U> extra=std::vector<U>(0x50180/4);
    U Grid(U index) const { return Word(P(extra.data())+0x50138+20*index); }
    static unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
    static float& Float(U a) { return *reinterpret_cast<float*>(a); }
    Original() {
        Check(dbType && bpType && Call(0x806bc0)==prop && Call(0x807c00)==prop && Call(0x807e70)==priority);
        bptest::ReleaseType(priority);
        U desc[26]{};
        Call(0x806d40,{0,0,0,0,P(desc)});
        Call(0x807860,{P(desc)});
        Check(desc[3]==1);
        Call(0x807820,{0,0,0,0,P(desc)});
        Call(0x807bc0,{},{P(desc)});
        Check(taskcounts32::Count(0x807da0)==1);
        Call(0x807be0);
        extra[0]=sim;
        Call(0x52e390,{32,32,0,0,P(extra.data()+1)});
        Word(sim+0x928)=P(extra.data());
        Call(0xb58b20,{0,P(extra.data())+0x280b8});
        for (U j=0;j<2;++j) Call(0xb5a790,{P(extra.data())+0x50138+20*j,32},{32});
    }
    ~Original() {
        for (U j=0;j<2;++j) Call(0xb5a800,{0,P(extra.data())+0x50138+20*j});
        Call(0x52e480,{0,0,0,0,P(extra.data()+1)});
        Word(sim+0x928)=P(&space);
    }
    void Begin(Scene d) {
        Check(!taskcounts32::Count(0x807da0) && Word(head)==head);
        Byte(P(propBP)+0xdc)=d.Width();
        Byte(P(propBP)+0xdd)=d.Height();
        Byte(P(propBP)+0xde)=d.Caps();
        Byte(P(propBP)+0x1e8)=d.Block();
        Byte(P(propBP)+0x1e9)=d.Destructible();
    }
    void Bind(U a,bool read) {
        U refs[][2]{{sim,simType},{P(propBP),bpType}};
        for (auto& ref:refs) {
            if (read) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void Priority(U a,bool read,Scene d) {
        int info[2]{d.Priority(1),d.Tick(2)};
        U owner[2]{};
        if (!read) {
            Call(0x807eb0,{0,0,0,0,a,P(info)});
            Call(0x8087c0,{0,0,0,0,0,a},{P(info),P(owner)});
            Call(0x808830,{},{a,P(info),P(owner)});
        } else {
            std::memset(info,0,sizeof(info));
            Call(0x807e90,{P(info),0,0,0,a});
            Check(info[0]==d.Priority(1) && info[1]==d.Tick(2));
            std::memset(info,0,sizeof(info));
            Call(0x808780,{a},{P(info),P(owner)});
            Check(info[0]==d.Priority(1) && info[1]==d.Tick(2));
            std::memset(info,0,sizeof(info));
            Call(0x808800,{0,0,0,0,a},{P(info),P(owner)});
            Check(info[0]==d.Priority(1) && info[1]==d.Tick(2));
        }
    }
    void Drop(U p,U j) {
        if (j%2) {
            U task=Call(0x808890,{p});
            Check(task==p+0x34);
            Call(0x808870,{0,task},{1});
        } else Call(0x808160,{},{p});
    }
    void Reset() {
        Check(!taskcounts32::Count(0x807da0) && database[12]==database[13]);
        Call(0x76cc90,{},{db});
        std::memset(database,0,sizeof(database));
        Call(0x76cb10,{},{db});
    }
    void Save(FILE* f,U i) {
        Scene d{i};
        Begin(d);
        U props[4]{};
        for (U j=0;j<d.Count();++j) {
            U id=Allocate(0x2ff00000);
            Check(id==d.Id(j));
            U p=props[j]=Call(0xefe00e,{},{0x2f0});
            std::memset(reinterpret_cast<void*>(p),0,0x2f0);
            Check(Call(0x806e80,{},{p,sim})==p);
            Word(p+0x190)=id;
            Word(p+0x194)=P(propBP);
            Float(p+0xa8)=d.X(j);
            Float(p+0xb0)=d.Z();
            Float(p+0x2cc)=Scalar(i+j);
            Float(p+0x2d0)=Scalar(i+j+1);
            Float(p+0x2d4)=Scalar(i+j+2);
            Byte(p+0x2e4)=d.Killed(j);
            Byte(p+0x2e5)=d.Marked(j);
            Word(p+0x1d8)=i%6;
            Call(0x76cdf0,{0,db},{id,p});
        }
        for (U j=d.Count();j--;) if (d.Bounded(j)) {
            U p=props[j];
            Word(p+0x2dc)=d.Priority(j);
            Word(p+0x2e0)=d.Tick(j);
            Word(p+0x2d8)=Call(0x76d670,{},{db,p});
        }
        Check(taskcounts32::Count(0x807da0)==int(d.Count()));
        {
            Writer a(f);
            Bind(P(&a),false);
            U owner[2]{},ref[2]{},p=props[0];
            Call(0x808190,{p,0,0,0,P(ref)});
            Check(ref[0]==p && ref[1]==prop);
            if (d.Database()) a.Write(dbType,database);
            else if (i%4==2) Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            else {
                U result[2]{};
                Call(0x807950,{0,0,0,0,0,P(&a)},{p,P(result)});
                Check(result[0]==1);
                Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
                Call(i%4==1?0x8084d0:0x8081d0,{p,0,0,0,0,P(&a)});
            }
            Priority(P(&a),false,d);
        }
        for (U j=0;j<d.Count();++j) Drop(props[j],j);
        Reset();
    }
    void Report(U p,U j,Scene d) {
        Check(Word(p+0x190)==d.Id(j) && Word(p+0x194)==P(propBP));
        Check(Float(p+0x2cc)==Scalar(d.i+j) && Float(p+0x2d0)==Scalar(d.i+j+1));
        Check(Float(p+0x2d4)==Scalar(d.i+j+2) && Byte(p+0x2e4)==d.Killed(j));
        Check(Byte(p+0x2e5)==(d.Marked(j)||d.Block()));
        Check(bool(Word(p+0x2e8))==d.Destructible() && (Word(p+0x2d8)!=~0u)==d.Bounded(j));
        std::printf("%d %d %d %d %d %d ",Byte(p+0x2e5),Byte(p+0x2e6),bool(Word(p+0x2e8)),
                    int(Word(p+0x2d8)),int(Word(p+0x2dc)),int(Word(p+0x2e0)));
    }
    void Load(FILE* f,U i) {
        Scene d{i};
        Begin(d);
        U single=0;
        {
            Reader a(f);
            Bind(P(&a),true);
            U owner[2]{};
            if (d.Database()) a.Read(dbType,database);
            else if (i%4==2) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Check(Word(info+4)==prop);
                single=Word(info);
                Word(info+16)=2;
            } else {
                U result[6]{};
                Call(0x808180,{P(result),0,0,0,P(&a)});
                single=result[0];
                Check(single && result[1]==prop && result[4]==1);
                Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(result)});
                Call(i%4==1?0x8084c0:0x8081c0,{P(&a),0,0,0,0,single});
            }
            Priority(P(&a),true,d);
        }
        for (U j=0;j<d.Count();++j) {
            U p=single?single:Find(d.Id(j));
            // 0x876e58. Restore bounded props in ascending entity ID order.
            if (!single && Word(p+0x2d8)!=~0u) Word(p+0x2d8)=Call(0x76d670,{},{db,p});
            Report(p,j,d);
        }
        Mask(reinterpret_cast<U*>(Grid(0)));
        Mask(reinterpret_cast<U*>(Grid(1)));
        for (U row=database[12];row<database[13];row+=20)
            std::printf("%d %d %d %x ",int(Word(row)),int(Word(row+4)),int(Word(row+16)),Word(Word(row+8)-4+0x190));
        if (single) {
            // No original ID or heap entry exists for an isolated pointer.
            Word(single+0x2d8)=~0u;
            Word(single+0x190)=Allocate(0x2ff00000);
            Drop(single,i);
        } else for (U j=0;j<d.Count();++j) Drop(Find(d.Id(j)),j);
        Mask(reinterpret_cast<U*>(Grid(0)));
        Mask(reinterpret_cast<U*>(Grid(1)));
        Reset();
    }
};
} // namespace entityser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitarchive32::RegisterUnit();
    dbarchive32::RegisterCollections();
    for (unsigned f:{0x10782c0,0x10782e0,0x10691c0,0x10691e0,0x1069200,0x1069220,0x1069240,
                     0x107d690,0x107d6b0,0x107d6f0,0x107d710,0x107d740,0x107d780,
                     0x806e20,0x807c20,0x806e50,0x806df0,0x8078f0,0x807c80,0x807920,0x807870,
                     0x8079d0,0x807ce0,0x807a00,0x8079a0,0x807b60,0x807d40,0x807b90,0x807b30,0xb661b0}) Call(f);
    int result=entityser::Run<entityser::Original>(argc>1?std::atoi(argv[1]):512);
    for (unsigned f:{0x10af930,0x10af900,0x10af8d0,0x10af870,0x10af840,0x10af7e0}) Call(f);
    dbarchive32::FinishCollections();
    unitarchive32::FinishUnit();
    return result;
}
