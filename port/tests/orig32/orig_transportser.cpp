#include "transport_archive.h"
#include "../transportser_fixture.h"

namespace transportser {
using namespace bvser32;
struct Original : transport32::Actors<count> {
    U type,points,links;
    U locator[5]{0,0,0,0x153efbc,0},vt[2]{P(locator),0};
    U formation[4]{P(vt+1),0,P(formation+2),P(formation+2)};
    FILE* seed=std::tmpfile();
    Original() {
        transport32::SetupRecords();
        for (U f:{0xb5ea60,0x106bf70,0x106bf90,0x106bfb0,0x106bff0,0x106c010,
                  0x6a6ee0,0x6a6f10,0x6a8870,0x6a6f40,0x6a7020,0x6a7050,0x6a88d0,0x6a7080}) Call(f);
        transport32::RegisterTransport();
        Call(0xb661b0);
        type=bptest::Describe(0x15469c8,0x158);
        points=Lookup(0x15469f0);
        links=Lookup(0x1546af8);
        Check(type && seed && Call(0x6aa230)==type && Word(type+0x18)==0x6a6f70);
        U raw[26]{};
        Call(0xb5cb00,{0,P(raw)});
        Call(0x6a6ed0,{P(raw)});
        Check(Word(raw[11]+4)==Lookup(0x15469a8));
        Call(0x6a6e90,{0,0,0,0,P(raw)});
        Check(raw[0]==0x131f4a4);
        bptest::ReleaseType(type);
    }
    ~Original() {
        CheckLinks();
        transport32::FinishTransport();
        entityset32::Release();
        std::fclose(seed);
    }
    U Make() {
        U info[6]{};
        Call(0x6a6f70,{},{0,0,0,P(info)});
        U p=info[0];
        Check(p && info[1]==type && info[4]==1 && Word(p)==0x1368974);
        Check(!Word(p+12) && !Word(p+16) && !Word(p+0x118) && !Word(p+0x130));
        return p;
    }
    void Destroy(U p) {
        // No gameplay effects during fixture cleanup. The borrowed formation,
        // occupants and linked unit are provided by the external archive owner.
        Call(0x664000,{p+16,0});
        Word(p+0x118)=0;
        Word(p+0x6c)=Word(p+0x68);
        Call(0x6ac420,{},{p});
        CheckLinks();
    }
    void Register(U a,bool reading) {
        Bind(a,reading);
        U ref[]{P(formation),Lookup(0x153efbc)};
        if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,a});
    }
    static U Bits(float f) { U v;std::memcpy(&v,&f,4);return v; }
    static void Field(bool read,U p,U v) {
        if (read) Check(Word(p)==v);else Word(p)=v;
    }
    void Points(U p,Sample s,U list,bool read) {
        if (!read) transport32::Resize(points,p,s.PointCount(list));
        Check(Word(p+8)-Word(p+4)==20*s.PointCount(list));
        for (U j=0;j<s.PointCount(list);++j) {
            auto d=s.At(list,j);
            U point=Word(p+4)+20*j;
            Field(read,point,d.Point());
            for (U k=0;k<4;++k) Field(read,point+4+k*4,Bits(d.Value(k)));
        }
    }
    void NamedPoints(U p,Sample s,bool read) {
        if (!read) {
            std::rewind(seed);
            {
                Writer w(seed);
                U n=s.i%4,b[4]{};
                std::fwrite(&n,4,1,seed);
                for (U j=1;j<=n;++j) {
                    transport32::SeedKey(seed,entityser::Name(j));
                    Points(P(b),s,2+j,false);
                    w.Write(points,b);
                }
                transport32::Clear(points,P(b));
            }
            std::rewind(seed);
            Reader r(seed);
            Call(0x6a92b0,{},{P(&r),p,1,0});
        }
        U node=Word(Word(p+4));
        Check(Word(p+8)==s.i%4);
        for (U j=1;j<=s.i%4;++j) {
            const auto& key=*reinterpret_cast<const reftest::Text*>(node+12);
            Check(std::string(reftest::Data(key),key.size)==entityser::Name(j));
            Points(node+40,s,2+j,true);
            Call(0x6ab500,{0,0,P(&node)});
        }
    }
    void State(U p,Sample s,bool read) {
        Field(read,p+12,Actor(s.Unit()));
        if (!read) Call(0x664000,{p+16,Actor(s.Link())});
        Check(Word(p+16)==(s.Link()?Actor(s.Link())+4:0));
        for (U j=0;j<3;++j) {
            auto& f=*reinterpret_cast<unsigned char*>(p+0x18+j);
            if (read) Check(f==s.Flag(j)); else f=s.Flag(j);
        }
        for (U j=0;j<7;++j) Field(read,p+0x1c+4*j,U(s.Number(j)));
        U offset[]{0x38,0x60,0x88,0xe8};
        for (U k=0;k<4;++k) {
            U set=p+offset[k];
            if (!read) Word(set+12)=Word(set+8)+4*s.Slots(k);
            Check(Word(set+12)-Word(set+8)==4*s.Slots(k));
            for (U j=0;j<s.Slots(k);++j) Field(read,Word(set+8)+4*j,actors[s.Cargo(k,j)].Entity());
        }
        if (!read) transport32::Resize(links,p+0xb0,s.ReservationCount());
        Check(Word(p+0xb8)-Word(p+0xb4)==16*s.ReservationCount());
        for (U j=0;j<s.ReservationCount();++j) {
            U r=Word(p+0xb4)+16*j;
            auto d=s.At(0,j);
            Field(read,r,d.Index());
            Field(read,r+4,d.Child());
            if (!read) Call(0x664000,{r+8,Actor(s.Reservation(j))});
            Check(Word(r+8)==(s.Reservation(j)?Actor(s.Reservation(j))+4:0));
        }
        for (U j=0;j<9;++j) Field(read,p+0xc0+4*j,Bits(s.F(j)));
        auto& active=*reinterpret_cast<unsigned char*>(p+0x110);
        if (read) Check(active==s.Flag(3));else active=s.Flag(3);
        Field(read,p+0x118,s.Flag(4)?P(formation):0);
        for (U j=0;j<3;++j) Field(read,p+0x11c+4*j,Bits(s.F(9+j)));
        NamedPoints(p+0x128,s,read);
        Points(p+0x134,s,1,read);
        Points(p+0x144,s,2,read);
    }
    void Save(FILE* file,U i) {
        Sample s{i};
        U p=Make();
        State(p,s,false);
        Writer writer(file);
        U w=P(&writer),owner[2]{},ref[]{p,type};
        Register(w,false);
        if (!s.Mode()) Call(0xb66e90,{0,0,0,0,0,w},{P(ref),2,P(owner)});
        else if (s.Mode()==1) writer.Write(type,reinterpret_cast<void*>(p));
        else Call(0x6aef90,{w},{p});
        Call(0x6afbb0,{p+0x118,P(owner),0,0,0,w});
        Destroy(p);
    }
    void Load(FILE* file,U i) {
        Sample s{i};
        Reader reader(file);
        U r=P(&reader),owner[2]{},p=0;
        Register(r,true);
        if (!s.Mode()) {
            U info=Call(0xb66610,{},{r,P(owner)});
            Check(Word(info+4)==type);
            Word(info+16)=2;
            p=Word(info);
        } else {
            p=Make();
            if (s.Mode()==1) reader.Read(type,reinterpret_cast<void*>(p));
            else Call(0x6aec60,{r},{p});
        }
        U link=1;
        Call(0x6afd90,{P(owner),0,0,0,r,P(&link)});
        Check(link==Word(p+0x118));
        State(p,s,true);
        Destroy(p);
    }
};
} // namespace transportser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<transportser::Original>(argc>1?std::atoi(argv[1]):512);
}
