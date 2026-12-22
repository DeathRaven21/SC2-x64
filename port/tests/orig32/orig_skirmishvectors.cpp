#include "bvser.h"
#include "statvalues.h"
#include "vector_length.h"
#include "menu_vector_cleanup.h"
#include "../skirmishvectors_fixture.h"

namespace skirmishvectors {
using bvser32::Word;
using stats32::Text;
inline std::string Read(U p) {
    const auto& text=*reinterpret_cast<Text*>(p);
    return std::string(text.c_str(),text.size);
}
inline void Set(U p,const std::string& s) { Call(0x405770,{0,p},{P(s.data()),U(s.size())}); }
struct Original {
    U rows[4]{},row[0xa8/4]{};
    U Options() { return P(rows); }
    U Choices() { return P(row)+0x98; }
    U At(U pos) const { return rows[1]+0xa8*pos; }
    U Item(U pos) const { return row[39]+0x54*pos; }
    U Size() const { return (rows[2]-rows[1])/0xa8; }
    ~Original() {
        Call(0xc81890,{Options()});
        Check(!rows[1] && !rows[2] && !rows[3]);
    }
    void Begin(U seed) {
        Check(Call(0xc6d720,{},{P(row)})==P(row));
        row[0]=seed;row[1]=seed*3;row[2]=seed*7;
        for (U k=0;k<5;++k) Set(P(row)+12+28*k,Field(seed,k));
    }
    void Choice(U at,U seed) {
        U source[0x54/4]{},copy[0x54/4]{};
        Check(Call(0xc6f0d0,{},{P(source)})==P(source));
        for (U k=0;k<3;++k) {
            Check(Read(P(source)+28*k).empty());
            Set(P(source)+28*k,Field(seed,k+5));
        }
        Call(0xc859c0,{0,0,0,0,0,P(source)},{P(copy)});
        if (Item(at)==row[40]) Call(0xc81800,{Choices(),P(copy)});
        else {
            U it=0;
            Check(Call(0xc81ea0,{0,0,0,0,0,Choices()},{P(&it),Item(at),P(copy)})==P(&it));
            Check(it==Item(at));
        }
        Call(0xc6f130,{},{P(copy)});
        for (U k=0;k<3;++k) Check(Read(Item(at)+28*k)==Read(P(source)+28*k));
        Call(0xc6f130,{},{P(source)});
    }
    void CloneChoice(U at,U from) { Call(0xc82980,{},{Choices(),Item(at),Item(from)}); }
    static std::string Contents(U p) {
        auto text=Row(Word(p),Word(p+4),Word(p+8));
        for (U k=0;k<5;++k) text+=":"+Read(p+12+28*k);
        for (U v=Word(p+0x9c);v!=Word(p+0xa0);v+=0x54)
            text+="|"+Read(v)+":"+Read(v+28)+":"+Read(v+56);
        return text;
    }
    static std::string ChoiceSize(U p) {
        U first=Word(p+0x9c);
        return Extent((Word(p+0xa0)-first)/0x54,(Word(p+0xa4)-first)/0x54);
    }
    void Add(U at) {
        std::printf(" %s",ChoiceSize(P(row)).c_str());
        auto before=Contents(P(row));
        if (At(at)==rows[2]) Call(0xc818e0,{Options()},{P(row)});
        else {
            U it=0;
            Check(Call(0xc82030,{0,0,0,0,0,Options()},{P(&it),At(at),P(row)})==P(&it));
            Check(it==At(at));
        }
        Check(Contents(At(at))==before);
        U copy[0xa8/4]{};
        Call(0xc85a20,{0,P(row)},{P(copy)});
        Check(Contents(P(copy))==before && copy[40]==copy[41]);
        if (row[39]!=row[40]) {
            Check(Word(At(at)+0x9c)!=row[39] && copy[39]!=row[39]);
            Set(copy[39],"changed");
            Check(Contents(P(row))==before);
        }
        Call(0xc817a0,{P(copy)+0x98});
        Check(!copy[39] && !copy[40] && !copy[41]);
        Call(0xc6efd0,{},{P(copy)});
        Call(0xc6efd0,{},{P(row)});
        Check(Contents(At(at))==before);
    }
    void Clone(U at,U from) { Call(0xc82d70,{},{Options(),At(at),At(from)}); }
    void Assign(U to,U from) {
        Check(Call(0xc854c0,{At(from),0,0,0,0,At(to)})==At(to));
    }
    void Erase(U first,U last) {
        U it=0;
        Check(Call(0xc820a0,{},{Options(),P(&it),At(first),At(last)})==P(&it));
        Check(it==At(first));
    }
    void Trace() const {
        std::printf(" options%s",Extent(Size(),(rows[3]-rows[1])/0xa8).c_str());
        for (U p=rows[1];p!=rows[2];p+=0xa8)
            std::printf("%s %s",ChoiceSize(p).c_str(),Contents(p).c_str());
    }
    static void Limits() {
        for (U f:{0xc82c60,0xc83090}) {
            HookJump(0xf0dc2a,reinterpret_cast<void*>(f==0xc82c60?
                vector32::CaptureThrow:vector32::CaptureAlignedThrow));
            vector32::captured=false;
            Call(f);
            Check(vector32::captured);
            std::puts(vector32::expectedMessage);
        }
    }
};
} // namespace skirmishvectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    menu32::Cleanup(0xc816e0,{0xc81786});
    menu32::Cleanup(0xc82980,{0xc82b00,0xc82bdf});
    menu32::Cleanup(0xc82d70,{0xc82efd,0xc82ffa});
    menu32::Cleanup(0xc85180,{0xc851f3});
    menu32::Cleanup(0xc85270,{0xc852ec});
    menu32::Cleanup(0xc857e0,{0xc8585c});
    menu32::Cleanup(0xc85b50,{0xc85bc4});
    menu32::Cleanup(0xc85bf0,{0xc85c6c});
    return skirmishvectors::Run<skirmishvectors::Original>(argc,argv);
}
