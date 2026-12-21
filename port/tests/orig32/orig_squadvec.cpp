#include "platoon_bp.h"
#include "statvalues.h"
#include "../squadvec_fixture.h"

namespace squadvec {
using namespace platoon32;
static U owner[2]{};
struct Vector { U proxy=0,begin=0,end=0,capacity=0; };
static constexpr U size=0x5c;
static void Sample(U addr,U code,bool fill) {
    int i=0;
    for (auto offset:{0,0x24,0x40}) {
        auto value=Label(code,i++);
        auto& text=*reinterpret_cast<stats32::Text*>(addr+offset);
        if (fill) Call(0x405770,{0,P(&text)},{P(value.data()),U(value.size())});
        Require(std::string(text.c_str(),text.size)==value);
    }
    if (fill) { Word(addr+28)=-code;Word(addr+32)=code; }
    Require(Word(addr+28)==-code && Word(addr+32)==code);
}
static void __cdecl SaveItem(U archive,U p,int version,U context) {
    Require(!version && context==P(owner));
    U code=Code(ordinal++);
    Sample(p,code,false);
    Call(Slot(archive,8),{0,archive},{code});
}
static void __cdecl LoadItem(U archive,U p,int version,U context) {
    Require(!version && context && !Word(context) && !Word(context+4));
    U code=0;
    Call(Slot(archive,9),{0,archive},{P(&code)});
    Require(code==Code(ordinal++));
    Sample(p,code,true);
}
struct Driver {
    Vector data;
    U index=Call(Slot(squads,6),{0,squads});
    Driver() {
        Require(index && !Word(squad+0x14) && !Word(squad+0x1c));
        owner[0]=P(&data);
        owner[1]=squads;
        Word(squad+0x14)=P(reinterpret_cast<void*>(SaveItem));
        Word(squad+0x1c)=P(reinterpret_cast<void*>(LoadItem));
    }
    ~Driver() {
        Call(0x576520,{},{P(&data)});
        Word(squad+0x14)=Word(squad+0x1c)=0;
    }
    void Check(Vector& v,bool fill) {
        Require(Call(Slot(index,1),{0,index},{P(&v)})==Count());
        Require(Call(0x5764a0,{P(&v)})==Count());
        for (U i=0;i<Count();++i) {
            U ref[2]{},copy[2]{};
            Call(Slot(index,0),{0,index},{P(ref),P(&v),i});
            Require(ref[0]==v.begin+i*size && ref[1]==squad);
            Require(Call(0x5764c0,{i,P(&v)})==ref[0] && Call(0x576a20,{i,P(&v)})==ref[0]);
            Require(Call(0x5772c0,{ref[0],0,0,0,P(copy)})==P(copy) && copy[0]==ref[0] && copy[1]==ref[1]);
            Sample(ref[0],Code(i),fill);
            if (!i && fill) {
                U tmp[size/4]{};
                constexpr U copyFns[]{0x577080,0x577fa0,0x578110};
                Call(copyFns[step%3],{0,0,0,0,0,ref[0]},{P(tmp)});
                Sample(P(tmp),Code(i),false);
                Call(0x578170,{P(tmp)});
            }
        }
    }
    void Process(FILE* file,U n,bool read) {
        if (read) {
            bvser32::Reader in(file);
            for (step=0;step<n;++step) {
                ordinal=0;
                Call(0xb66560,{squads,0,0,0,P(&in)},{P(&data),P(owner)});
                Require(ordinal==Count());
                Check(data,false);
            }
            return;
        }
        bvser32::Writer out(file);
        for (step=0;step<n;++step) {
            U old=(data.end-data.begin)/size;
            if (step&1) Call(0x576480,{0,0,0,0,0,P(&data)},{Count()});
            else Call(Slot(index,2),{0,index},{P(&data),Count()});
            for (U i=old;i<Count();++i) {
                U p=data.begin+i*size;
                Require(Word(p+28)==~0u && Word(p+32)==~0u && !Word(p+20));
            }
            Check(data,true);
            Vector copy;
            Require(Call(0x5776f0,{0,P(&data)},{P(&copy)})==P(&copy));
            Check(copy,false);
            if (step%3==1 && Count()) {
                Call(0x576860,{},{P(&copy),49});
                U mid=copy.begin+Count()/2*size,pos=0;
                Call(0x576c10,{0,0,0,0,0,P(&copy)},{P(&pos),mid,copy.end-size});
                Require(pos==mid);
                Sample(pos,Code(Count()-1),false);
                Call(0x576c80,{},{P(&copy),P(&pos),mid,mid+size});
                Check(copy,false);
            }
            if (step&1) Call(0x577520,{0,P(&copy),P(&data)});
            Call(0x576520,{},{P(&copy)});
            Check(data,false);
            stats32::Text text{};
            Call(Slot(squads,4),{0,squads},{P(&text),P(owner)});
            Lexical(Name(squads),stats32::Take(text),&data);
            ordinal=0;
            Call(0xb66df0,{P(&out),0,0,0,squads},{P(&data),P(owner)});
            Require(ordinal==Count());
        }
    }
};
} // namespace squadvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoon32::Prepare();
    int result=squadvec::Run<squadvec::Driver>(argc,argv);
    platoon32::Shutdown();
    return result;
}
