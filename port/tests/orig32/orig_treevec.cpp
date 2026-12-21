#include "animtree.h"
#include "blueprint_vector.h"

namespace abilityvec {
static U transitions;
static void Text(stats32::Text& item,U code,U i,bool fill) {
    auto value=Label(code,i);
    if (fill) Call(0x405770,{0,P(&item)},{P(value.data()),U(value.size())});
    Check(std::string(item.c_str(),item.size)==value);
}

static void Transition(tree32::Transition& item,U code,bool fill) {
    Text(item.name,code,0,fill);
    if (fill) item.target=int(code);
    Check(item.target==int(code));
}

struct Ops {
    static U Type() { return Lookup(kind ? 0x1536028 : 0x1535fa8); }
    static U Element() { return Lookup(kind ? 0x1535f78 : 0x1535f44); }
    static void Begin(Vector& v) {
        Check(Word(Element()+8)==(kind ? 64u : 32u));
        Check(Call(kind ? 0x5570f0 : 0x5570a0,{P(&v)})==P(&v));
        Check(!v.begin && !v.end && !v.cap);
        Check(Call(kind ? 0x557e30 : 0x557e10)==Element());
    }
    static void Sample(U p,U code,bool fill) {
        if (!kind) {
            Transition(*reinterpret_cast<tree32::Transition*>(p),code,fill);
            return;
        }
        auto& item=*reinterpret_cast<tree32::State*>(p);
        auto& data=item.data;
        auto& events=item.transitions;
        Text(item.name,code,1,fill);
        if (fill) {
            item.id=int(code);
            item.parent=~int(code);
            item.node=code%3;
            for (U i=0;i<4;++i) data.flags[i]=bool(code&(1u<<i));
            data.start=int(code+1);
            Call(Slot(transitions,2),{0,transitions},{P(&events),code%4});
        }
        Check(item.id==int(code) && item.parent==~int(code));
        Check(item.node==code%3 && data.start==int(code+1));
        for (U i=0;i<4;++i) Check(data.flags[i]==bool(code&(1u<<i)));
        Check(Call(Slot(transitions,1),{0,transitions},{P(&events)})==code%4);
        for (U i=0;i<code%4;++i) Transition(events.begin[i],code+i,fill);
    }
    static void Resize(Vector& v,U count) { Call(kind ? 0x557730 : 0x557600,{},{P(&v),count}); }
    static void Copy(Vector& dest,const Vector& src) {
        Check(Call(kind ? 0x559bb0 : 0x558d90,{0,P(&src)},{P(&dest)})==P(&dest));
    }
    static void Assign(Vector& dest,const Vector& src) {
        if (kind) Check(Call(0x559c50,{P(&dest),0,0,0,P(&src)})==P(&dest));
        else Check(Call(0x559a80,{0,0,0,0,P(&dest)},{P(&src)})==P(&dest));
    }
    static void Swap(Vector& a,Vector& b) {
        auto addr=trial%4==1 ? (kind ? 0x5592f0 : 0x559220) : (kind ? 0x559730 : 0x5596e0);
        U first=a.begin,second=b.begin;
        Call(addr,{P(&a),0,P(&b)});
        Check(a.begin==second && b.begin==first);
        Call(addr,{P(&a),0,P(&a)});
        Check(a.begin==second);
    }
    static void Reserve(Vector& v,U count) {
        Call(kind ? 0x5581d0 : 0x557ee0,{0,P(&v)},{count});
        Check(Call(kind ? 0x5588b0 : 0x5584b0,{P(&v)})>=count);
    }
    static void Destroy(Vector& v) {
        if (trial%5==3) Call(kind ? 0x559db0 : 0x559d70,{P(&v)});
        if (kind) Call(trial%2 ? 0x557100 : 0x5577d0,{0,0,0,0,P(&v)});
        else Call(trial%2 ? 0x5570b0 : 0x5576c0,{0,0,0,0,P(&v)});
        Check(!v.begin && !v.end && !v.cap);
    }
    static void End(Vector& v) {
        Destroy(v);
        auto t=Type();
        for (U pass=0;pass<2;++pass) {
            U copy[26]{};
            Call(0xb5cb00,{0,P(copy)});
            copy[0]=Word(t);
            copy[25]=Word(t+0x64);
            if (pass) Call(kind ? 0x5596a0 : 0x559660,{0,0,0,0,P(copy)});
            else Check(Call(Slot(t,2),{0,P(copy)},{0})==P(copy));
            Check(copy[0]==0x131f4a4);
        }
    }
    static void Placement(U src,U code) {
        for (U pass=0;pass<3;++pass) {
            alignas(8) U object[16]{};
            U dest=P(object);
            if (kind) Call(pass==0 ? 0x55a910 : 0x55ac90,{0,0,0,0,0,src},{dest});
            else Call(pass==0 ? 0x55a8d0 : 0x55ac00,{0,0,0,0,dest,src});
            Sample(dest,code,false);
            const U drops[]={0x55a8e0,0x55ac60,0x55acf0};
            const U stateDrops[]={0x55a960,0x55ace0,0x55ad20};
            Call(kind ? stateDrops[pass] : drops[pass],{dest,0,0,0,dest});
        }
        Vector copy;
        Call(kind ? 0x558370 : 0x558080,{0,src,src,0,0,P(&copy)});
        U stride=Word(Element()+8);
        Check(copy.end-copy.begin==stride);
        Sample(copy.begin,code,false);
        U it=0;
        Check(Call(kind ? 0x5588f0 : 0x5584f0,{0,0,src,0,0,P(&copy)},{P(&it),copy.begin})==P(&it));
        Check(it==copy.begin && copy.end-copy.begin==stride*2);
        Sample(copy.begin,code,false);
        Sample(copy.begin+stride,code,false);
        Destroy(copy);
    }
    static void Verify(const Vector& v,U i,U p) {
        Check(Call(kind ? 0x557760 : 0x557650,{0,P(&v)})==Count());
        Check(Call(kind ? 0x557770 : 0x557660,{i,P(&v)})==p);
        Check(Call(kind ? 0x558360 : 0x558070,{i,P(&v)})==p);
        U ref[2]{};
        Check(Call(kind ? 0x5591b0 : 0x559180,{p,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==p && ref[1]==Element());
        U first=0,last=0,cur=0,other=0;
        auto edges=trial%2 ? (kind ? 0x559d90 : 0x558ed0) : (kind ? 0x5588d0 : 0x5584d0);
        Call(edges,{P(&first),P(&v)});
        Call(edges+16,{P(&last),P(&v)});
        Check(first==v.begin && last==v.end);
        Call(kind ? 0x558cd0 : 0x558cc0,{P(&cur),i},{P(&first)});
        Check(cur==p);
        Check(Call(kind ? 0x558eb0 : 0x558e70,{P(&cur),P(&first)})==i);
        Check(Call(kind ? 0x558ec0 : 0x558e80,{P(&cur),0,P(&last)}));
        Check(Call(kind ? 0x55af90 : 0x55ad30,{P(&cur)})==p);
        Call(kind ? 0x55afa0 : 0x55ad40,{P(&cur)});
        Check(cur==p+Word(Element()+8));
        Call(kind ? 0x558e90 : 0x558e50,{P(&other),first});
        Call(kind ? 0x558ea0 : 0x558e60,{P(&other),i});
        Check(Call(kind ? 0x55b130 : 0x55b110,{P(&other)})==p);
        Call(kind ? 0x55b140 : 0x55b120,{P(&other)});
        Check(Call(kind ? 0x558f40 : 0x558f10,{P(&cur),0,P(&other)}));
        Call(kind ? 0x558f20 : 0x558ef0,{P(&other),first});
        Call(kind ? 0x558f30 : 0x558f00,{P(&other),i+1});
        Check(other==cur);
    }
    static void SaveExtra(U a,U p,U owner) {
        if (trial%2) Check(Call(kind ? 0x559340 : 0x559270,{0,0,0,0,0,a},{p,owner})==a);
        else Call(kind ? 0x559980 : 0x559910,{},{a,p,owner});
    }
    static void LoadExtra(U a,U p,U blank) {
        if (trial%2) Check(Call(kind ? 0x5592b0 : 0x5591e0,{a},{p,blank})==a);
        else Call(kind ? 0x559950 : 0x5598e0,{0,0,0,0,a},{p,blank});
    }
};
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    tree32::RegisterTree();
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 384;
    U t=Lookup(0x1535fa8);
    transitions=Call(Slot(t,6),{0,t});
    for (U k=0;k<2;++k) Cases<Driver<Ops>,2>(n,"treevec32.tmp",k);
    for (U fn:{0x109e560u,0x109e590u,0x109e5c0u,0x109e620u,0x10a1950u}) Call(fn);
}
