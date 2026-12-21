#include "unit_archive.h"
#include "entity_db_archive.h"
#include "taskcounts.h"
#include "../blipser_fixture.h"

namespace entityser {
using namespace bvser32;
struct Original : unitarchive32::World {
    U mesh[0x88/4]{0x135e858};
    U pose[0x84/4]{};
    U registry=Lookup(0x154e340);
    U info=bptest::Describe(0x1544cd0,52),list=bptest::Describe(0x1544da0,16);
    U blip=bptest::Describe(0x1544cf8,0x768),index=Call(Slot(list,6),{0,list});
    static unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
    static float& Float(U a) { return *reinterpret_cast<float*>(a); }
    static int Count() { return taskcounts32::Count(0x682610); }
    Original() {
        Check(registry && index==list+100 && Call(0x681070,{0,0x18d783c})==info);
        Check(Call(0x681520,{0,0x18d791c})==blip && Call(0x681580,{0,0x18d792c})==blip && Call(0x6815e0,{0,0x18d7940})==blip);
        Check(Call(0x683850)==info && Call(0x68b310)==list);
        U desc[26]{};
        Call(0x67ad90,{0,0,0,0,P(desc)});
        Call(0x67add0,{P(desc)});
        Check(desc[3]==1);
        Call(0x5fd3b0,{},{P(pose)});
        Float(P(pose)+0x28)=4.5f;
        bptest::ReleaseType(info);
        bptest::ReleaseType(list);
    }
    ~Original() { Call(0x5ee220,{},{P(pose)}); }
    void Bind(U a,bool read) {
        World::Bind(a,read);
        U ref[]{P(mesh),Lookup(0x15371cc)};
        Check(ref[1]);
        if (read) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,a});
    }
    static U New(U size) {
        U p=Call(0xefe00e,{},{size});
        std::memset(reinterpret_cast<void*>(p),0,size);
        return p;
    }
    void Fill(U p,U key) {
        Word(p+4)=Contact::Mask(key);
        Byte(p)=Contact::Visible(key);
        Float(p+36)=Scalar(key);
        Float(p+40)=Scalar(key+1);
        Float(p+44)=Scalar(key+2);
        Byte(p+48)=Contact::Dead(key);
    }
    void Verify(U p,U key,bool retain=false) {
        Check(Word(p+4)==Contact::Mask(key) && Byte(p)==Contact::Visible(key));
        if (Byte(p)) {
            Check(Float(p+36)==Scalar(key) && Float(p+40)==Scalar(key+1));
            Check(Float(p+44)==Scalar(key+2) && Byte(p+48)==Contact::Dead(key));
        } else if (retain) Check(Float(p+36)==711.f && Byte(p+48));
    }
    void Extra(U a,bool read,Contact d) {
        U value[13]{},v[4]{},owner[2]{};
        if (read) {
            Float(P(value)+36)=711;
            Byte(P(value)+48)=1;
            Call(0x67ade0,{},{a,P(value)});
        } else {
            Fill(P(value),d.i);
            Call(0x67adf0,{},{a,P(value)});
        }
        Verify(P(value),d.i,read);
        if (read) {
            std::memset(value,0,sizeof(value));
            if (d.i%2) Call(0x687a60,{0,0,0,0,a},{P(value),P(owner)});
            else Check(Call(0x686fb0,{a},{P(value),P(owner)})==a);
        } else {
            if (d.i%2) Call(0x687a90,{},{a,P(value),P(owner)});
            else Check(Call(0x687000,{0,0,0,0,0,a},{P(value),P(owner)})==a);
        }
        Verify(P(value),d.i);
        Call(Slot(index,2),{0,index},{P(v),read?(d.i+5)%10:d.i%10});
        if (read) {
            if (d.i%2) Call(0x68b160,{0,0,0,0,a},{P(v),P(owner)});
            else Check(Call(0x68ab00,{a},{P(v),P(owner)})==a);
        } else {
            for (U j=0;j<d.i%10;++j) Fill(v[1]+52*j,d.i+j);
            if (d.i%2) Call(0x68b190,{},{a,P(v),P(owner)});
            else Check(Call(0x68ac00,{0,0,0,0,0,a},{P(v),P(owner)})==a);
        }
        Check(Call(Slot(index,1),{0,index},{P(v)})==d.i%10);
        bptest::Lexical(list,P(v));
        for (U j=0;j<d.i%10;++j) {
            U ref[2]{};
            Call(Slot(index,0),{0,index},{P(ref),P(v),j});
            Check(ref[0]==v[1]+52*j && ref[1]==info);
            Verify(ref[0],d.i+j);
        }
        Call(Slot(index,2),{0,index},{P(v),0});
        if (v[1]) Call(0xefe003,{},{v[1]});
    }
    void Reset() {
        Check(!Count() && !database[2] && Word(head)==head);
        Call(0x76cc90,{},{db});
        std::memset(database,0,sizeof(database));
        Call(0x76cb10,{},{db});
    }
    void Remove(Contact d,U single=0) {
        for (U j=0;j<d.Count();++j) {
            U p=single?single:Find(d.Id(j));
            if (single) Word(p+0x190)=Allocate(0x30100000);
            if (j%2) Call(0x67b5f0,{0,p},{1});
            else Call(0x686250,{},{p});
        }
        if (d.Source()) {
            U u=Find(d.Prefix())-8;
            Call(0x7a6dd0,{},{u});
        }
        Reset();
    }
    void Save(FILE* f,U i) {
        Contact d{i};
        U source=0;
        if (d.Source()) {
            source=New(0x9b8);
            Check(Call(0x795480,{},{source,sim})==source);
            Word(source+0x198)=Allocate(d.Prefix());
            Word(source+0x19c)=P(blueprint);
            Word(source+0x1e0)=i%6;
            Call(0x76cdf0,{0,db},{d.Prefix(),source+8});
            U links=Lookup(0x1551d48)+100;
            Call(Slot(links,2),{0,links},{source+0x990,d.Count()});
        }
        for (U j=0;j<d.Count();++j) {
            U p=New(0x768);
            Check(Call(0x67b6f0,{},{p,sim})==p);
            Word(p+0x190)=Allocate(0x30100000);
            Check(Word(p+0x190)==d.Id(j));
            Word(p+0x194)=P(blueprint);
            Word(p+0x1d8)=(i+j)%6;
            Call(0x664000,{p+0x2cc,source});
            Byte(p+0x2d4)=d.Flag(j,1);
            for (U k=0;k<3;++k) Float(p+0x2d8+4*k)=Scalar(i+j+k);
            Byte(p+0x2f0)=d.Flag(j,2);
            Byte(p+0x372)=d.Flag(j,3);
            Byte(p+0x37a)=d.Flag(j,4);
            for (U k=0;k<3;++k) Byte(p+0x754+k)=d.Flag(j,k+5);
            Call(Slot(index,2),{0,index},{p+0x758,d.Armies(j)});
            for (U k=0;k<d.Armies(j);++k) Fill(Word(p+0x75c)+52*k,d.Key(j,k));
            for (U k=0;k<d.Armies(j);++k) {
                U dest=Word(p+0x75c)+52*k,flags=Word(dest+4);
                if (flags&2) Word(dest+8)=P(mesh);
                if (flags&4) Word(dest+20)=Word(dest+28)=P(pose);
            }
            Call(0x76cdf0,{0,db},{d.Id(j),p});
            if (source) Word(Word(source+0x990)+4*j)=p;
        }
        Check(Count()==int(d.Count()));
        {
            Writer a(f);
            Bind(P(&a),false);
            U p=Find(d.Id(0)),ref[]{p,blip},owner[2]{};
            if (d.Database()) a.Write(registry,database);
            else if (i%4==2) Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            else {
                U result[2]{};
                Call(0x67c670,{0,0,0,0,0,P(&a)},{p,P(result)});
                Check(result[0]==1);
                Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
                Call(0x67c830,{},{P(&a),p});
            }
            Extra(P(&a),false,d);
        }
        Remove(d);
    }
    void Load(FILE* f,U i) {
        Contact d{i};
        U single=0;
        {
            Reader a(f);
            Bind(P(&a),true);
            U owner[2]{};
            if (d.Database()) a.Read(registry,database);
            else if (i%4==2) {
                U out=Call(0xb66610,{},{P(&a),P(owner)});
                Check(Word(out+4)==blip);
                single=Word(out);
                Word(out+16)=2;
            } else {
                U result[6]{};
                Call(0x67c750,{},{P(&a),1,P(owner),P(result)});
                single=result[0];
                Check(single && result[1]==blip && result[4]==1);
                Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(result)});
                Call(0x67c820,{},{P(&a),single});
            }
            Extra(P(&a),true,d);
        }
        Check(Count()==int(d.Count()));
        U source=d.Source()?Find(d.Prefix())-8:0;
        U first=0,control=0;
        if (source) Check(Word(source+0x994)-Word(source+0x990)==4*d.Count());
        for (U j=0;j<d.Count();++j) {
            U p=single?single:Find(d.Id(j));
            Check(Word(p+0x190)==d.Id(j) && Word(p+0x194)==P(blueprint));
            Check(Word(p+0x2cc)==(source?source+4:0) && Byte(p+0x2d4)==d.Flag(j,1));
            if (source) Check(Word(Word(source+0x990)+4*j)==p);
            for (U k=0;k<3;++k) Check(Float(p+0x2d8+4*k)==Scalar(i+j+k));
            Check(Byte(p+0x2f0)==d.Flag(j,2) && Byte(p+0x372)==d.Flag(j,3) && Byte(p+0x37a)==d.Flag(j,4));
            for (U k=0;k<3;++k) Check(Byte(p+0x754+k)==d.Flag(j,k+5));
            Check(Word(p+0x760)-Word(p+0x75c)==52*d.Armies(j));
            for (U k=0;k<d.Armies(j);++k) Verify(Word(p+0x75c)+52*k,d.Key(j,k));
            for (U k=0;k<d.Armies(j);++k) {
                U dest=Word(p+0x75c)+52*k,flags=Word(dest+4);
                if (!Byte(dest)) continue;
                Check(Word(dest+8)==((flags&2)?P(mesh):0));
                Check(bool(Word(dest+20))==bool(flags&4));
                if (!Word(dest+20)) continue;
                if (!first) { first=Word(dest+20); control=Word(dest+24); }
                Check(Word(dest+20)==first && Word(dest+28)==first && Float(first+0x28)==4.5f);
                Check(control && Word(dest+24)==control && Word(dest+32)==control);
            }
        }
        Remove(d,single);
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitarchive32::RegisterUnit();
    dbarchive32::RegisterCollections();
    for (unsigned f:{0x1068de0,0x1068e00,0x1068e20,0x1068e40,0x1068e60,0x1068e90,
                     0x1068ed0,0x1068ef0,0x1068f10,0x1068f30,0x10782c0,0x10782e0,0x106f170,0x106f190,0x106f230,0x106f260,0x106f2a0,
                     0x106f4c0,0xb661b0}) Call(f);
    for (unsigned f:{0x67ae30,0x681040,0x67ae60,0x67ae00,0x67c610,0x6814f0,0x67c640,0x67c590,
                     0x67c6f0,0x681550,0x67c720,0x67c6c0,0x67c880,0x6815b0,0x67c8b0,0x67c850,0xb661b0}) Call(f);
    int rc=entityser::Run<entityser::Original>(argc>1?std::atoi(argv[1]):512);
    if (bvser32::Word(0x193650c)&1) Call(0x10a6b90);
    for (unsigned f:{0x10a6d10,0x10a6910,0x10a68e0,0x10a68b0,0x10a6820,0x10a67c0}) Call(f);
    dbarchive32::FinishCollections();
    unitarchive32::FinishUnit();
    return rc;
}
