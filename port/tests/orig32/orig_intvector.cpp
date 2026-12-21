#include "bvser.h"
#include "statvalues.h"
#include "../abilityvec_fixture.h"

namespace abilityvec {
using bvser32::Lookup;
using bvser32::Slot;
using bvser32::Word;
using Vector=stats32::Vector<int>;
struct Integers {
    U type,index,element;
    Vector v{};
    const char* Name() const { return reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})); }
    Integers() {
        bvser32::Redirect();
        Call(0xb5d550);
        Call(0x1070200);
        element=Lookup(0x152f56c);
        type=Lookup(0x1546ac0);
        Check(element && type==0x1939870 && Word(type+8)==16);
        Check(Word(type+20)==0x6a8dc0 && Word(type+28)==0x6a8cc0);
        Check(Call(0xb5c9c0,{},{P(Name())})==type && !Call(Slot(type,7),{0,type}));
        index=Call(Slot(type,6),{0,type});
        Check(index==type+0x64);
        std::printf("%s %d\n",Name(),int(Word(type+12)));
    }
    ~Integers() {
        if (v.begin) Call(0xbbc8a0,{},{P(v.begin)});
        U other[26]{};
        Call(0xb5cb00,{0,P(other)});
        other[0]=Word(type);
        other[25]=Word(index);
        Call(Slot(type,2),{0,P(other)},{0});
        Check(other[0]==0x131f4a4);
        Call(0x10a7b40);
        Call(0x10a7cf0);
        Check(Word(type)==0x131f4a4);
    }
    void Verify(bool fill) {
        Check(Call(Slot(index,1),{0,index},{P(&v)})==Count());
        for (U i=0;i<Count();++i) {
            U ref[2]{};
            Check(Call(Slot(index,0),{0,index},{P(ref),P(&v),i})==P(ref));
            Check(ref[0]==P(v.begin+i) && ref[1]==element);
            int value=i==0 ? -1 : i==1 ? INT32_MIN : i==2 ? INT32_MAX : int(Code(i)*0x9e3779b9u);
            if (fill) v.begin[i]=value;
            Check(v.begin[i]==value);
        }
    }
    void Save(FILE* file,U n) {
        bvser32::Writer out(file);
        for (trial=0;trial<n;++trial) {
            Call(Slot(index,2),{0,index},{P(&v),Count()});
            Verify(true);
            if (trial==1) Call(0x6aa280,{0,P(&v)},{42});
            if (trial%2) {
                Vector other{};
                Call(0x6acde0,{0,P(&v),P(&v)});
                Call(0x6acde0,{0,P(&v),P(&other)});
                Check(!v.begin);
                Call(0x6acde0,{0,P(&other),P(&v)});
                Verify(false);
            }
            U ref[]{P(&v),type};
            stats32::Text text{};
            Call(Slot(type,4),{0,type},{P(&text),P(ref)});
            Lexical(Name(),stats32::Take(text),&v);
            out.Write(type,&v);
        }
    }
    void Load(FILE* file,U n) {
        bvser32::Reader in(file);
        for (trial=0;trial<n;++trial) {
            in.Read(type,&v);
            Verify(false);
        }
    }
};
} // namespace abilityvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace abilityvec;
    Cases<Integers,1>(argc>1 ? U(std::atoi(argv[1])) : 256,"intvector32.tmp",0);
}
