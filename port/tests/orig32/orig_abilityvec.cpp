#include "abilitytypes.h"
#include "statvalues.h"
#include "game_rules.h"
#include "../abilityvec_fixture.h"

namespace abilityvec {
using bvser32::Slot;
using bvser32::Word;
using bvser32::Lookup;

struct Vector { U proxy=0,begin=0,end=0,cap=0; };
static_assert(sizeof(Vector)==16);
static U owner[2]{};
static U strings;

static void Text(U object,U code,bool fill) {
    auto& data=*reinterpret_cast<stats32::Vector<stats32::Text>*>(object);
    U count=code%3;
    if (fill) Call(Slot(strings,2),{0,strings},{object,count});
    Check(Call(Slot(strings,1),{0,strings},{object})==count);
    for (U i=0;i<count;++i) {
        auto& item=data.begin[i];
        auto text=Label(code,i);
        if (fill) Call(0x405770,{0,P(&item)},{P(text.data()),U(text.size())});
        Check(std::string(item.c_str(),item.size)==text);
    }
}

static void Sample(U p,U code,bool fill) {
    if (kind==0) {
        if (fill) {
            Word(p)=code%4;
            Word(p+24)=~code;
            Word(p+28)=code;
        }
        Check(Word(p)==code%4 && Word(p+24)==~code && Word(p+28)==code);
        Text(p+4,code,fill);
    } else if (kind==1) {
        auto& scale=*reinterpret_cast<float*>(p);
        auto& flags=*reinterpret_cast<std::uint16_t*>(p+36);
        U value=(code&1)|((code&2)<<7);
        if (fill) {
            scale=code+0.5f;
            flags=value;
        }
        Check(scale==code+0.5f && flags==value);
        Text(p+4,code,fill);
        Text(p+20,code+1,fill);
    } else {
        Text(p,code,fill);
        Text(p+16,code+1,fill);
    }
}

static void __cdecl SaveItem(U a,U p,int version,U context) {
    Check(context==P(owner) && !version);
    auto code=Code(ordinal++);
    Sample(p,code,false);
    Call(Slot(a,8),{0,a},{code});
}
static void __cdecl LoadItem(U a,U p,int version,U context) {
    Check(context && !Word(context) && !Word(context+4) && !version);
    U code=0;
    Call(Slot(a,9),{0,a},{P(&code)});
    Check(code==Code(ordinal++));
    Sample(p,code,true);
}

struct Item {
    alignas(8) U storage[10]{};
    Item() {
        if (kind==0) Call(0x545920,{P(storage)});
        else Call(kind==1 ? 0x545e40 : 0x5466a0,{},{P(storage)});
    }
    ~Item() {
        const U drop[]={0x549610,0x5495b0,0x546740};
        Call(drop[kind],{0,0,0,0,P(storage)});
    }
};

struct Driver {
    Vector data;
    U t,element,index,stride;
    const char* name;
    Driver() {
        const U vectorTypes[]={0x15352b8,0x1535348,0x15353d0};
        const U elementTypes[]={0x1535040,0x15350e0,0x15351a8};
        t=Lookup(vectorTypes[kind]);
        element=Lookup(elementTypes[kind]);
        index=Call(Slot(t,6),{0,t});
        stride=Word(element+8);
        name=ability32::Name(t);
        Check(Word(t+8)==16 && stride==(kind==1 ? 40u : 32u) && Word(t+0x14) && Word(t+0x1c));
        Check(index==t+0x64 && !Call(Slot(t,7),{0,t}) && Call(0xb5c9c0,{},{P(name)})==t);
        Check(!Word(element+0x14) && !Word(element+0x1c) && Call(0x5494d0+kind*32)==element);
        std::printf("%s %d\n",name,int(Word(t+12)));
        owner[0]=P(&data);
        owner[1]=t;
        Word(element+0x14)=P(reinterpret_cast<void*>(SaveItem));
        Word(element+0x1c)=P(reinterpret_cast<void*>(LoadItem));
        Check(Call(kind==0 ? 0x5481c0 : kind==1 ? 0x5481a0 : 0x549c70,{P(&data)})==P(&data));
    }
    ~Driver() {
        Destroy(data);
        Word(element+0x14)=Word(element+0x1c)=0;
        for (int pass=0;pass<2;++pass) {
            U raw[26]{};
            Call(0xb5cb00,{0,P(raw)});
            raw[0]=Word(t);
            raw[25]=Word(index);
            if (pass) Call(0x54c230+0x40*kind,{0,0,0,0,P(raw)});
            else Check(Call(Slot(t,2),{0,P(raw)},{0})==P(raw));
            Check(raw[0]==0x131f4a4);
        }
    }
    static void Destroy(Vector& v) {
        if (kind==0) Call(trial%2 ? 0x5481d0 : 0x548b70,{0,0,0,0,P(&v)});
        if (kind==1) Call(0x5481b0,{P(&v)});
        if (kind==2) Call(0x549c80,{P(&v)});
        Check(!v.begin && !v.end && !v.cap);
    }
    static void Placement(U src,U code) {
        for (int pass=0;pass<3;++pass) {
            alignas(8) U raw[10]{};
            U dest=P(raw);
            if (!kind) {
                Call(pass==0 ? 0x54df70 : 0x54e550,{0,0,0,0,dest,src});
                Sample(dest,code,false);
                Call(pass==0 ? 0x54df80 : pass==1 ? 0x54e5b0 : 0x54e660,{0,0,0,0,dest});
            } else if (kind==1) {
                Call(pass==0 ? 0x54df10 : 0x54e4f0,{0,0,0,0,0,src},{dest});
                Sample(dest,code,false);
                Call(pass==0 ? 0x54df60 : pass==1 ? 0x54e540 : 0x54e650,{dest,0,0,0,dest});
            } else {
                Call(pass==0 ? 0x54dfc0 : 0x54e5f0,{0,src},{dest});
                Sample(dest,code,false);
                Call(pass==0 ? 0x54e010 : pass==1 ? 0x54e640 : 0x54e6a0,{dest,0,0,0,dest});
            }
        }
    }
    void Verify(Vector& v,bool fill) {
        const U sizes[]={0x548210,0x5489f0,0x549590},access[]={0x548220,0x548a10,0x5495a0};
        Check(Call(Slot(index,1),{0,index},{P(&v)})==Count());
        Check(Call(sizes[kind],{P(&v),P(&v)})==Count());
        const U edges[]={0x54d0d0,0x54d090,0x54d110};
        U first=0,last=0;
        Call(edges[kind],{P(&first),P(&v)});
        Call(edges[kind]+16,{P(&last),P(&v)});
        Check(first==v.begin && last==v.end);
        for (U i=0;i<Count();++i) {
            U ref[2]{},copy[2]{};
            Check(Call(Slot(index,0),{0,index},{P(ref),P(&v),i})==P(ref));
            Check(ref[0]==v.begin+i*stride && ref[1]==element);
            Check(Call(access[kind],{i,P(&v)})==ref[0]);
            Check(Call(0x54bb90+kind*0x30,{ref[0],0,0,0,P(copy)})==P(copy));
            Check(copy[0]==ref[0] && copy[1]==element);
            Sample(ref[0],Code(i),fill);
            if (!i && fill) Placement(ref[0],Code(i));
            if (!kind) Check(Call(0x548230,{i,P(&v)})==ref[0]);
            if (kind==2) Check(Call(0x549e20,{i,P(&v)})==ref[0]);
        }
    }
    void Save(FILE* file,U n) {
        bvser32::Writer out(file);
        Vector previous;
        U a=P(&out);
        for (trial=0;trial<n;++trial) {
            if (kind==0 && trial%3==1) Call(0x548af0,{},{P(&data),Count()});
            else Call(Slot(index,2),{0,index},{P(&data),Count()});
            Verify(data,true);
            Vector copy;
            if (kind==1) Check(Call(0x54cad0,{},{P(&copy),P(&data)})==P(&copy));
            else Check(Call(kind==0 ? 0x54cd00 : 0x54cec0,{0,P(&data)},{P(&copy)})==P(&copy));
            Verify(copy,false);
            if (kind==0) Check(Call(0x54cda0,{P(&previous),0,0,0,P(&copy)})==P(&previous));
            else Check(Call(kind==1 ? 0x54cb80 : 0x54cf60,{},{P(&previous),P(&copy)})==P(&previous));
            Verify(previous,false);
            if (trial==1) {
                if (kind==2) Call(0x549c90,{},{P(&data),32});
                else Call(kind==0 ? 0x549990 : 0x549650,{0,P(&data)},{32});
            }
            if (trial%2) {
                if (!kind) Call(trial%4==1 ? 0x54bc60 : 0x54c360,{P(&data),0,P(&copy)});
                else Call(kind==1 ? 0x54bd30 : 0x54bdc0,{0,P(&data),P(&copy)});
            }
            Destroy(copy);
            Verify(data,false);
            stats32::Text text{};
            Call(Slot(t,4),{0,t},{P(&text),P(owner)});
            Lexical(name,stats32::Take(text),&data);
            ordinal=0;
            Call(0xb66df0,{a,0,0,0,t},{P(&data),P(owner)});
            if (Count()) {
                Item extra;
                Sample(P(&extra),Code(Count()),true);
                const U save[]={0x54bcb0,0x54bd40,0x54bdd0};
                if (trial%2) Check(Call(save[kind],{0,0,0,0,0,a},{P(&extra),P(owner)})==a);
                else Call(0x54c890+kind*0x70,{},{a,P(&extra),P(owner)});
            }
            Check(ordinal==Count()+!!Count());
        }
        if (!kind) Call(0x54d0f0,{P(&previous)});
        if (kind==1) Call(0x54d0b0,{P(&previous)});
        if (kind==2) Call(0x54d130,{P(&previous)});
        Destroy(previous);
    }
    void Load(FILE* file,U n) {
        bvser32::Reader in(file);
        U a=P(&in);
        for (trial=0;trial<n;++trial) {
            ordinal=0;
            Call(0xb66560,{t,0,0,0,a},{P(&data),P(owner)});
            Verify(data,false);
            if (Count()) {
                Item extra;
                U blank[2]{};
                const U load[]={0x54bc20,0x54bcf0,0x54bd80};
                if (trial%2) Check(Call(load[kind],{a},{P(&extra),P(blank)})==a);
                else Call(0x54c860+kind*0x70,{0,0,0,0,a},{P(&extra),P(blank)});
                Sample(P(&extra),Code(Count()),false);
            }
            Check(ordinal==Count()+!!Count());
        }
    }
};
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    ability32::RegisterTypes();
    U ruleType=rules32::RegisterRules();
    Check(Call(0x54e6b0)==ruleType);
    U stringType=Lookup(0x1535450);
    strings=Call(Slot(stringType,6),{0,stringType});
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 384;
    for (U k=0;k<3;++k) Cases<Driver>(n,"abilityvec32.tmp",k);
    // The archive lookup map holds each vector's original name pointer.
    // Run the static name and type destructors only after the last lookup.
    for (U k=0;k<3;++k) {
        Call(0x109dce0+0x30*k);
        Call(0x109dd70+0x60*k);
        Check(Word(0x1937928+0x68*k)==0x131f4a4);
    }
    Call(0x10a1950);
    ability32::EndTypes();
}
