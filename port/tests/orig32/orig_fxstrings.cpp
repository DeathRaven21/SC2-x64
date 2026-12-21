#include "blueprint_types.h"
#include "../fxstrings_fixture.h"

namespace fxstrings {
using namespace bvser32;
using Text32=stats32::Text;
struct Original {
    U type,index;
    Original() {
        Redirect();
        Call(0xb5ea60);
        Call(0x1077380);
        Call(0xb661b0);
        type=bptest::Describe(0x154c880,16);
        index=Call(Slot(type,6),{0,type});
        Check(index==type+0x64 && Word(type+28)==0x73bc60 && Word(type+20)==0x73bd20);
        bptest::ReleaseType(type);
    }
    ~Original() {
        Call(0x10abc50);
        Call(0x10abd10);
    }
    static void Put(U dest,const std::string& text) {
        Call(0x405770,{0,dest},{P(text.data()),U(text.size())});
    }
    static U Size(U p) { return Call(0x73bd80,{p}); }
    static U At(U p,U i) { return Call(0x73bf40,{i,0,p}); }
    template<class A> void Transfer(A& archive,Data d,bool read) {
        Text32 local[3]{};
        U fields[]{P(local),P(local),P(local+3),P(local)},p=P(fields);
        U n=read ? d.Prior():d.Count();
        Call(Slot(index,2),{0,index},{p,n});
        for (U j=0;j<n;++j) {
            U where=At(p,j);
            Check(!Word(where+20));
            Put(where,Text((read?110:0)+d.i+j));
        }
        if (!read) {
            if (d.Fill()) {
                Text32 fill{};
                fill.capacity=15;
                Put(P(&fill),Text(d.i+5));
                Call(0x73bda0,{0,p},{Size(p)+2,P(&fill)});
                Call(0x4034a0,{0,P(&fill)});
            }
            if (d.Insert()) {
                U cap=Size(p)+4;
                Call(0x73bf70,{cap,0,0,0,p},{At(p,1),At(p,0),At(p,2)});
            }
            if (d.Erase()) Call(0x73bef0,{0,At(p,3),0,0,0,p},{At(p,1)});
        }
        if (d.i%2) {
            if (read) Call(0xb66560,{type,0,0,0,P(&archive)},{p,0});
            else Call(0xb66df0,{P(&archive),0,0,0,type},{p,0});
        } else Call(Word(type+(read?28:20)),{},{P(&archive),p,0,0});
        auto expected=d.Expected();
        Check(Call(Slot(index,1),{0,index},{p})==Size(p) && Size(p)==expected.size());
        for (U j=0;j<Size(p);++j) {
            U ref[2]{};
            Call(Slot(index,0),{0,index},{P(ref),p,j});
            Check(ref[0]==At(p,j) && ref[1]==Lookup(0x152f5a8));
            const auto& t=*reinterpret_cast<Text32*>(ref[0]);
            Check(std::string(t.c_str(),t.size)==expected[j]);
        }
        if (d.i<6) bptest::Lexical(type,p);
        Storage(Size(p),Call(0x73bf50,{p}),fields[0]==P(local));
        Call(Slot(index,2),{0,index},{p,0});
        Check(!Size(p));
        if (fields[0]!=P(local)) {
            Check(Word(P(local))==P(local+3));
            Call(0xefe003,{},{fields[0]});
        }
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Writer a(f); Transfer(a,{i},false); }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) { anires::sequence=i; Reader a(f); Transfer(a,{i},true); }
    }
};
} // namespace fxstrings
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return anires::Run<fxstrings::Original>(argc>1?std::atoi(argv[1]):512,"fxstrings32.tmp");
}
