#include "recon_key.h"
#include "../reconkey_fixture.h"

namespace reconkey {
using namespace bvser32;
static U key,map,list,index;

struct Original {
    reconkey32::References refs;
    static void Register() {
        reconkey32::Register();
        key=bptest::Describe(0x1544d18,12);
        map=bptest::Describe(0x1544e60,12);
        list=bptest::Describe(0x1544e08,16);
        Require(Call(0x6838f0)==key && Call(0x681640,{0,0x18d7954})==key);
        index=Call(Slot(list,6),{0,list});
        Require(index==list+100);
    }
    static void Finish() { reconkey32::Finish(); }
    void Fill(U p,const Sample& d) {
        for (U j=0;j<d.Count();++j) refs.Add(p,d.Id(j),d.Owner(j),d.Contact(j));
        U v=p+16;
        Call(Slot(index,2),{0,index},{v,d.Size()+4});
        Call(Slot(index,2),{0,index},{v,d.Size()});
        for (U j=0;j<d.Size();++j) {
            U ref[2]{};
            Call(Slot(index,0),{0,index},{P(ref),v,j});
            Require(ref[0]==Word(v+4)+4*j && ref[1]==Lookup(0x1544d7c));
            Word(ref[0])=refs.Contact(d.Contact(j+1));
        }
    }
    void Write(FILE* file,U i) {
        reconkey32::Database db;
        Sample d{i};
        Fill(db.p,d);
        Writer w(file);
        refs.Bind(P(&w),false);
        U single[3]{0,0,d.Id(5)};
        U ptr=refs.Contact(d.Contact(4)),owner[2]{};
        if (i&1) w.Write(key,single);
        else Call(0x687b30,{},{P(&w),P(single),P(owner)});
        Call(0x687ae0,{P(&ptr),P(owner),0,0,0,P(&w)});
        w.Write(map,db.words+1);
        w.Write(list,db.words+4);
    }
    void Read(FILE* file,U i) {
        reconkey32::Database db;
        Sample d{i};
        Fill(db.p,{i+1});
        Reader r(file);
        refs.Bind(P(&r),true);
        U single[3]{},owner[2]{};
        if (i&1) r.Read(key,single);
        else Call(0x687b00,{0,0,0,0,P(&r)},{P(single),P(owner)});
        Require(!single[0] && single[2]==d.Id(5));
        U ptr=1;
        Call(0x687ad0,{P(owner),0,0,0,P(&r),P(&ptr)});
        Require(ptr==refs.Contact(d.Contact(4)));
        r.Read(map,db.words+1);
        r.Read(list,db.words+4);
        U head=Word(db.p+8),it=Word(head);
        Require(Word(db.p+12)==d.Count());
        for (U j:d.Order()) {
            Require(it!=head && Word(it+12)==refs.Source(d.Owner(j)));
            Require(Word(it+20)==d.Id(j) && Word(it+24)==refs.Contact(d.Contact(j)));
            U cmp=Call(0x67c920,{it+12,0,P(single)});
            Require(cmp==U(d.Id(j)<single[2]));
            Call(0x684e70,{0,0,P(&it)});
        }
        U lower=Call(0x684a20,{db.p+4,0,P(single)});
        Require(lower==head || Word(lower+20)>=single[2]);
        Require(it==head && Call(Slot(index,1),{0,index},{db.p+16})==d.Size());
        for (U j=0;j<d.Size();++j) Require(Word(Word(db.p+20)+j*4)==refs.Contact(d.Contact(j+1)));
        bptest::Lexical(map,db.p+4);
        bptest::Lexical(list,db.p+16);
    }
    ~Original() { Require(!Word(refs.Source(1)) && !Word(refs.Source(2))); }
};
} // namespace reconkey

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<reconkey::Original>(argc>1 ? std::atoi(argv[1]):512,"reconkey32.tmp");
}
