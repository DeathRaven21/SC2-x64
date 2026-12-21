#include "unit_types.h"
#include "blueprint_vector.h"
#include "../entitybp.h"
#include "game_rules.h"

namespace abilityvec {
struct Ops {
    static U Type() {
        static constexpr U ids[]={0x153a0b0,0x153a0e8,0x153a134,0x153a168,0x153a1e0,0x153a268,0x153a2e0};
        return Lookup(ids[kind]);
    }
    static U Element() {
        static constexpr U ids[]={0x152f590,0x152f93c,0x151d864,0x1539e44,0x1539ef0,0x153a004,0x153a05c};
        return Lookup(ids[kind]);
    }
    static void Text(U p,U code,U i,bool fill) {
        auto label=Label(code,i);
        if (fill) Call(0x405770,{0,p},{P(label.c_str()),U(label.size())});
        const auto& t=*reinterpret_cast<const stats32::Text*>(p);
        Check(std::string(t.c_str(),t.size)==label);
    }
    static void Labels(U p,U code,bool fill) {
        const U t=Lookup(0x1535450),index=Call(Slot(t,6),{0,t});
        if (fill) Call(Slot(index,2),{0,index},{p,code%5});
        Check(Call(Slot(index,1),{0,index},{p})==code%5);
        for (U i=0;i<code%5;++i) Text(Word(p+4)+i*28,code,i+7,fill);
    }
    static void Sample(U p,U code,bool fill) {
        switch (kind) {
        case 3:
            Text(p,code,0,fill);
            Labels(p+28,code,fill);
            break;
        case 4: {
            auto* v=reinterpret_cast<float*>(p);
            auto& flag=*reinterpret_cast<unsigned char*>(p+0x5c);
            if (fill) { v[0]=float(code); v[1]=-float(code); flag=code%2; }
            Check(v[0]==float(code) && v[1]==-float(code) && flag==code%2);
            for (U i=0;i<3;++i) Text(p+8+28*i,code,i,fill);
            break;
        }
        case 5: {
            auto& flag=*reinterpret_cast<unsigned char*>(p+4);
            if (fill) { Word(p)=code%4; flag=code%2; }
            Check(Word(p)==code%4 && flag==code%2);
            Labels(p+8,code,fill);
            break;
        }
        case 6:
            Text(p,code,0,fill);
            Text(p+28,code,1,fill);
            break;
        default: std::abort();
        }
    }
    static void Verify(const Vector&,U,U p) {
        U ref[2]{};
        U position=p;
        Check(Call(0x5a7470,{P(&position)})==p);
        Check(Call(0x5a02f0+kind*0x30,{p,0,0,0,P(ref)})==P(ref) && ref[0]==p && ref[1]==Element());
    }
    static void Copy(Vector& dest,const Vector& src) {
        static constexpr U copy[]={0x5a2cb0,0x5a2430,0x5a26b0,0x5a2860,0x5a2a80,0x5a3290,0x5a2e80};
        if (kind==3) Check(Call(copy[kind],{0,P(&src)},{P(&dest)})==P(&dest));
        else Check(Call(copy[kind],{},{P(&dest),P(&src)})==P(&dest));
    }
    static void Assign(Vector& dest,const Vector& src) {
        static constexpr U set[]={0x5a2d70,0x5a2510,0x5a2770,0x5a2910,0x5a2b30,0x5a3340,0x5a2f60};
        if (kind==3) Check(Call(set[kind],{P(&dest),0,0,0,P(&src)})==P(&dest));
        else if (kind==0 || kind>=5) Check(Call(set[kind],{P(&dest)},{P(&src)})==P(&dest));
        else Check(Call(set[kind],{},{P(&dest),P(&src)})==P(&dest));
    }
    static void Swap(Vector& a,Vector& b) {
        static constexpr U swap[]={0x5a1690,0x5a1510,0x5a1560,0x5a15d0,0x5a1620,0x5a17c0,0x5a1700};
        static constexpr U other[]={0,0x5a05d0,0,0x5a06b0,0,0x5a08e0,0x5a0810};
        const U method=other[kind] && trial%4==1 ? other[kind] : swap[kind];
        Call(method,{P(&a),P(&a),P(&a)});
        Call(method,{P(&a),P(&a),P(&b)});
    }
    static void Reserve(Vector& v,U n) {
        static constexpr U reserve[]={0x59c4f0,0x59b840,0x59bbc0,0x59be50,0x59c190,0x59ce20,0x59c630};
        Call(reserve[kind],{0,P(&v)},{n});
    }
    static void Destroy(Vector& v) {
        static constexpr U drop[]={0x450570,0x598390,0x598460,0x5984e0,0x598530,0x5986c0,0x598580};
        static constexpr U alternate[]={0x450570,0x5999d0,0x599b60,0x599c70,0x599e20,0x59a2f0,0x599fb0};
        if (kind==2 && trial%3==1) {
            Call(0x598490,{},{P(&v)});
            Check(v.begin==v.end);
        }
        if (kind==3 || kind==5) {
            U first=0,last=0;
            Call(0x5a35d0,{P(&first),P(&v)});
            Call(kind==3 ? 0x5a3510 : 0x5a3550,{P(&last),P(&v)});
            Check(first==v.begin && last==v.end);
            if (trial%3==1) {
                Call(kind==3 ? 0x5a3520 : 0x5a3610,{P(&v)});
                Check(v.begin==v.end);
            }
        }
        if (kind==4 && trial%2) Call(0x599e20,{},{P(&v)});
        else Call((trial%2 ? alternate : drop)[kind],{P(&v),0,0,0,P(&v)});
        Check(!v.begin && !v.end && !v.cap);
    }
    static void LoadExtra(U archive,U p,U blank) {
        if (kind==3 || kind==5) {
            Check(Call(kind==3 ? 0x5a0670 : 0x5a07d0,{archive},{p,blank})==archive);
        } else Call(0xb66560,{Element(),0,0,0,archive},{p,blank});
    }
    static void Placement(U src,U code) {
        U tmp[24]{};
        U p=P(tmp);
        const U extra[][3]={{0x5a59a0,0x5a62e0,0x59b6a0},{0x5a5a00,0x5a6340,0x59b700},
                            {0x5a6400,0x5a6400,0x5a5ad0},{0x5a5a60,0x5a63a0,0x59b770}};
        for (U pass=0;pass<2;++pass) {
            auto fn=extra[kind-3][pass];
            for (U place:{0u,p}) Call(fn,{0,src,0,0,0,src},{place});
            Sample(p,code,false);
            Call(extra[kind-3][2],{0,0,0,0,p});
        }
        if (kind==3) Call(0x59f0c0,{0,src},{p});
        if (kind==4) Call(0x59f130,{0,0,0,0,0,src},{p});
        if (kind==5) Call(0x5a5310,{0,1},{p,src});
        if (kind==6) Call(0x59f1d0,{0,0,0,0,0,src},{p});
        Sample(p,code,false);
        U drop[]={0x59b6a0,0x59b700,0x59b7c0,0x59b770};
        Call(drop[kind-3],{0,0,0,0,p});
    }
};

struct Direct {
    Vector data;
    U type=Ops::Type(),element=Ops::Element();
    U index=Call(Slot(type,6),{0,type});
    U owner[2]{P(&data),type};
    Direct() {
        Check(Word(type+8)==16 && index==type+0x64 && Word(type+20) && Word(type+28));
        std::printf("%s %d\n",bptest::Name(type),Word(type+12));
    }
    ~Direct() { Ops::Destroy(data); }
    void CheckList(Vector& v,bool fill) {
        Check(Call(Slot(index,1),{0,index},{P(&v)})==Count());
        for (U i=0;i<Count();++i) {
            U ref[2]{};
            Call(Slot(index,0),{0,index},{P(ref),P(&v),i});
            U p=v.begin+Word(element+8)*i;
            Check(ref[0]==p && ref[1]==element);
            Ops::Verify(v,i,p);
            if (kind==0) {
                auto& value=*reinterpret_cast<unsigned char*>(p);
                if (fill) value=static_cast<unsigned char>(Code(i));
                Check(value==static_cast<unsigned char>(Code(i)));
                unsigned char copy=0;
                Call(0x5a6e70,{P(&copy),p});
                Call(0x5a6e80);
                Check(copy==value);
            } else if (kind==1) {
                Ops::Text(p,Code(i),i,fill);
                if (!i) {
                    for (U fn:{0x5a5920,0x5a6260}) {
                        stats32::Text extra{};
                        Call(fn,{0,p},{0});
                        Call(fn,{0,p},{P(&extra)});
                        Ops::Text(P(&extra),Code(i),i,false);
                        Call(0x5a5970,{0,0,0,0,P(&extra)});
                    }
                }
            }
            else {
                auto& value=*reinterpret_cast<float*>(p);
                if (fill) value=-float(Code(i))*.25f;
                Check(value==-float(Code(i))*.25f);
            }
        }
    }
    void Save(FILE* f,U n) {
        bvser32::Writer out(f);
        Vector previous;
        if (kind==1) {
            previous.begin=previous.end=previous.cap=1;
            Call(0x598380,{P(&previous)});
            Check(!previous.begin && !previous.end && !previous.cap);
        }
        for (trial=0;trial<n;++trial) {
            Call(Slot(index,2),{0,index},{P(&data),Count()});
            CheckList(data,true);
            Vector copy;
            Ops::Copy(copy,data);
            CheckList(copy,false);
            Ops::Assign(previous,copy);
            CheckList(previous,false);
            if (trial==1) Ops::Reserve(data,32);
            if (trial%2) Ops::Swap(data,copy);
            Ops::Destroy(copy);
            CheckList(data,false);
            reftest::Text text;
            Call(Slot(type,4),{0,type},{P(&text),P(owner)});
            Lexical(bptest::Name(type),std::string(reftest::Data(text),text.size),&data);
            Call(0xb66df0,{P(&out),0,0,0,type},{P(&data),P(owner)});
        }
        Ops::Destroy(previous);
    }
    void Load(FILE* f,U n) {
        bvser32::Reader in(f);
        for (trial=0;trial<n;++trial) {
            Call(0xb66560,{type,0,0,0,P(&in)},{P(&data),P(owner)});
            CheckList(data,false);
        }
    }
};
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unit32::Register();
    Call(0xb661b0);
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 896;
    for (U k=0;k<3;++k) Cases<Direct,7>(n,"unitvec32.tmp",k);
    for (U k=3;k<7;++k) Cases<Driver<Ops>,7>(n,"unitvec32.tmp",k);
    for (U fn=0x10a11c0;fn<=0x10a12e0;fn+=0x30) Call(fn);
    for (U fn=0x10a1400;fn<=0x10a1640;fn+=0x60) Call(fn);
    entitytest::Shutdown();
}
