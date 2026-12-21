#include "transport_records.h"
#include "../transportrecords_fixture.h"

namespace transportrecords {
using namespace bvser32;
struct Original : transport32::Actors<count> {
    U types[3]{};
    Original() {
        transport32::SetupRecords();
        for (U f:{0x6a2930,0x6a2960,0x6a79b0,0x6a2990,0x6a2b70,0x6a2ba0,0x6a7bf0,0x6a2bd0,
                  0x6a2ee0,0x6a2f10,0x6a7fc0,0x6a2f40}) Call(f);
        transport32::RegisterRecords();
        Call(0xb661b0);
        types[0]=bptest::Describe(0x1546934,16);
        types[1]=bptest::Describe(0x1546960,20);
        types[2]=bptest::Describe(0x1546980,88);
        Check(Call(0x6aa190)==types[0] && Call(0x6aa1b0)==types[1] && Call(0x6aa1f0)==types[2]);
        for (U t:types) bptest::ReleaseType(t);
        for (U f:{0x6a28b0,0x6a2af0,0x6a2e60}) {
            U data[26]{};
            Call(0xb5cb00,{0,P(data)});
            Call(f,{0,0,0,0,P(data)});
            Check(data[0]==0x131f4a4);
        }
        for (U f:{0x6a28f0,0x6a2b30,0x6a2ea0}) Call(f);
    }
    ~Original() { CheckLinks();transport32::FinishRecords(); }
    struct Records {
        U reserved[4],point[5];
        alignas(8) U pickup[22];
        Records() {
            std::memset(reserved,0xcc,sizeof(reserved));
            std::memset(point,0xcc,sizeof(point));
            std::memset(pickup,0xcc,sizeof(pickup));
            Call(0x6a2780,{P(reserved)});
            Call(0x6a29c0,{P(point)});
            Call(0x6a2c00,{0,0,0,0,P(pickup)});
            for (U v:reserved) Check(!v);
            for (U v:point) Check(!v);
            for (U j=0;j<9;++j) Check(!pickup[j]);
            Check(pickup[12]==pickup[13] && !(pickup[20]&255));
        }
        ~Records() {
            Call(0x664000,{P(reserved+2),0});
            if (pickup[12]!=pickup[15]) Call(0xefe003,{},{pickup[12]});
        }
    };
    static U Bits(float f) { U v;std::memcpy(&v,&f,4);return v; }
    void Save(FILE* file,U i) {
        CheckLinks();
        Data d{i};
        Records r;
        U* p=r.pickup;
        Call(0x6a2790,{P(r.reserved),Actor(d.Link())},{d.Index(),d.Child()});
        Call(0x6a29e0,{P(r.point),d.Point()},{Bits(d.Value(9)),Bits(d.Value(10)),Bits(d.Value(11))});
        Check(!r.point[4]);
        r.point[4]=Bits(d.Value(12));
        for (U j=0;j<9;++j) p[j]=Bits(d.Value(j));
        for (U j=0;j<d.Pending();++j) p[16+j]=actors[d.Member(j)].Entity();
        p[13]=p[12]+d.Pending()*4;
        p[20]=d.Active();
        Writer w(file);
        U a=P(&w),owner[2]{},objects[]{P(r.reserved),P(r.point),P(p)};
        Bind(a,false);
        U direct[]{0x6ac6f0,0x6ac780,0x6af820},field[]{0x6ad1d0,0x6ad240,0x6afb60};
        for (U j=0;j<3;++j) {
            if (i%3==0) w.Write(types[j],reinterpret_cast<void*>(objects[j]));
            else if (i%3==1) Call(direct[j],{0,0,0,0,0,a},{objects[j],P(owner)});
            else Call(field[j],{},{a,objects[j],P(owner)});
        }
    }
    void Load(FILE* file,U i) {
        CheckLinks();
        Data d{i};
        Records r;
        U* p=r.pickup;
        Call(0x664000,{P(r.reserved+2),Actor(1+d.Link()%count)});
        Reader reader(file);
        U a=P(&reader),owner[2]{},objects[]{P(r.reserved),P(r.point),P(p)};
        Bind(a,true);
        U direct[]{0x6ac660,0x6ac730,0x6af710},field[]{0x6ad1a0,0x6ad210,0x6afb30};
        for (U j=0;j<3;++j) {
            if (i%3==0) reader.Read(types[j],reinterpret_cast<void*>(objects[j]));
            else if (i%3==1) Call(direct[j],{a},{objects[j],P(owner)});
            else Call(field[j],{0,0,0,0,a},{objects[j],P(owner)});
        }
        Check(r.reserved[0]==d.Index() && r.reserved[1]==d.Child());
        Check(r.reserved[2]==(d.Link()?Actor(d.Link())+4:0));
        Check(r.point[0]==d.Point());
        for (U j=0;j<4;++j) Check(r.point[1+j]==Bits(d.Value(9+j)));
        for (U j=0;j<9;++j) Check(p[j]==Bits(d.Value(j)));
        Check((p[20]&255)==d.Active() && p[13]-p[12]==d.Pending()*4);
        for (U j=0;j<d.Pending();++j) Check(Word(p[12]+j*4)==actors[d.Member(j)].Entity());
    }
};
} // namespace transportrecords
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<transportrecords::Original>(argc>1?std::atoi(argv[1]):1024);
}
