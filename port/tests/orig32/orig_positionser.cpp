#include "position_archive.h"
#include "../positionser_fixture.h"

namespace positionser {
using namespace position32archive;
using brain32archive::type;
struct Point { float x,y,z; };
struct Brain {
    U p=0;
    explicit Brain(bool create=true) : p(create?brain32archive::Create():0) {}
    U& Query() const { return Word(p+0xd8); }
    U Make(U owner) const {
        U q=Call(0xefe00e,{},{0x34});
        Query()=Call(0x856110,{},{q,owner});
        Require(Query()==q);
        return q;
    }
    ~Brain() { if (p) Call(0x637f00,{},{p}); }
};
struct Points {
    U words[4]{};
    U Addr() { return P(words); }
    U Size() { return Call(Slot(indexed,1),{0,indexed},{Addr()}); }
    void Resize(U n) { Call(Slot(indexed,2),{0,indexed},{Addr(),n}); }
    Point& At(U i) {
        U r[2]{};
        Call(Slot(indexed,0),{0,indexed},{P(r),Addr(),i});
        Require(r[0]==words[1]+i*12 && r[1]==pointType);
        return *reinterpret_cast<Point*>(r[0]);
    }
    ~Points() { if (words[1]) Call(0xbbc8a0,{},{words[1]}); }
};
struct Original {
    static void Register() {
        position32archive::Register();
        bptest::Describe(0x153fb48,52);
        bptest::Describe(0x155bdd0,16);
        Require(Call(0x630a20)==queryType && Call(0x855c60)==queryType);
        Require(Call(0x85f980)==vectorType && Word(vectorType+20)==0x8585b0 && Word(vectorType+28)==0x858490);
        U t[26]{};
        Call(0x857900,{P(t)});
        Require(t[3]==1);
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(queryType);
        Call(0x8578c0,{0,0,0,0,P(t)});
    }
    static void Finish() {
        bptest::ReleaseType(vectorType);
        bptest::ReleaseType(queryType);
        Call(0x10b12c0);
        position32archive::Finish();
    }
    static void CheckType(U q) {
        U ref[2]{};
        bptest::CheckObject(q,queryType);
        Require(Call(0x859510,{q,0,0,0,P(ref)})==P(ref));
        Require(ref[0]==q && ref[1]==queryType);
        Require(Call(0x63c3f0,{},{P(ref)})==q);
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        Brain b;
        U owner[2]{},brain=d.Link()?b.p:0,q=b.Make(brain);
        CheckType(q);
        *reinterpret_cast<Point*>(q+4)=d.Point<Point>(71);
        Points list;
        list.Resize(17);
        list.Resize(8);
        for (U n=0;n<8;++n) list.At(n)=d.Point<Point>(n+45);
        bptest::Lexical(vectorType,list.Addr());
        auto& items=*reinterpret_cast<Points*>(q+0x10);
        items.Resize(d.Count());
        for (U n=0;n<d.Count();++n) items.At(n)=d.Point<Point>(n);
        Point p{};
        Regs radius{};
        radius.xmm3=0x3f800000;
        Call(0x857380,radius,{q,P(&p)});
        Writer a(file);
        if (d.Mode()) cmdlist32::Bind(a,false,b.p,type);
        Regs writer{};
        writer.edi=P(&a);
        if (i&1) Call(0x85f6c0,writer,{list.Addr(),P(owner)});
        else Call(0x85f920,{},{P(&a),list.Addr(),P(owner)});
        if (d.Mode()==0) {
            U ref[]{b.p,type};
            Call(0xb66e90,writer,{P(ref),2,P(owner)});
        } else if (d.Mode()==1) Call(0x63be50,{P(owner),q},{P(&a)});
        else if (d.Mode()==2) a.Write(queryType,reinterpret_cast<void*>(q));
        else {
            U out[]{0,1};
            switch (d.Mode()) {
            case 3: Call(0x857940,{},{P(&a),q,1,0,P(out)}); break;
            case 4: Call(0x8579f0,writer,{q,P(out)}); break;
            case 5: Call(0x857a30,writer,{q,P(out)}); break;
            default: Call(0x8594a0,writer,{q,P(out)}); break;
            }
            Require(out[0]==1 && out[1]==1);
            if (d.Mode()==3) Call(0x857be0,{},{P(&a),q,1,0});
            else if (d.Mode()==4) Call(0x859550,{q},{P(&a)});
            else Call(0x85d2c0,{P(&a)},{q});
        }
        Require(Call(0x82b740,{P(owner),brain},{P(&a)})==P(&a));
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        Brain b(d.Mode()!=0);
        Points list;
        U owner[2]{};
        Reader a(file);
        if (d.Mode()) cmdlist32::Bind(a,true,b.p,type);
        if (i&1) Call(0x85f680,{P(&a)},{list.Addr(),P(owner)});
        else Call(0x85f8f0,{0,0,0,0,P(&a)},{list.Addr(),P(owner)});
        Require(list.Size()==8);
        for (U n=0;n<8;++n) d.Check(list.At(n),n+45);
        U out[6]{};
        if (!d.Mode()) {
            U info=Call(0xb66610,{},{P(&a),P(owner)});
            Require(Word(info) && Word(info+4)==type);
            Word(info+16)=2;
            b.p=Word(info);
        } else if (d.Mode()==1) Call(0x63bb10,{P(owner),0,0,0,0,P(&a)},{b.p+0xd8});
        else if (d.Mode()==2) {
            U q=b.Make(d.Link()?0:b.p);
            Point p{};
            Regs radius{};
            radius.xmm3=0x40000000;
            Call(0x857380,radius,{q,P(&p)});
            a.Read(queryType,reinterpret_cast<void*>(q));
        } else {
            if (d.Mode()==3) Call(0x857b10,{},{P(&a),1,0,P(out)});
            else if (d.Mode()==4) Call(0x857b30,{0,0,0,0,P(&a)},{P(out)});
            else Call(0x859500,{P(out),0,0,0,P(&a)});
            Require(out[0] && out[1]==queryType && out[4]==1);
            b.Query()=out[0];
            Require(Word(out[0]+0x30)==(d.Link()?b.p:0));
            if (d.Mode()==3) Call(0x857bd0,{},{P(&a),out[0],1,0});
            else Call(d.Mode()==4?0x859540:0x85d230,{P(&a),out[0]});
        }
        U q=b.Query(),linked=0;
        Call(0x82b6e0,{P(owner),0,0,0,P(&a),P(&linked)});
        Require(q && linked==(d.Link()?b.p:0) && Word(q+0x30)==linked);
        CheckType(q);
        auto& result=*reinterpret_cast<Point*>(q+4);
        d.Check(result,71);
        auto& items=*reinterpret_cast<Points*>(q+0x10);
        Require(items.Size()==d.Count());
        for (U n=0;n<d.Count();++n) d.Check(items.At(n),n);
        Require(Call(0x857e20,{0,q+0x20})==U(d.Filter()));
        Call(0x856550,{0,0,0,0,q});
        d.Print(result);
        if (d.Mode()>2) {
            b.Query()=0;
            Call(0x8594e0,{},{q});
        }
    }
};
} // namespace positionser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<positionser::Original>(argc>1 ? std::atoi(argv[1]):512,"positionser32.tmp");
}
