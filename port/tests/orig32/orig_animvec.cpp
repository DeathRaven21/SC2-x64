#include "anim.h"
#include "blueprint_vector.h"

namespace abilityvec {
static anim32::Raw raw;

static void Text(stats32::Text& item,U code,U i,bool fill) {
    auto value=Label(code,i);
    if (fill) Call(0x405770,{0,P(&item)},{P(value.data()),U(value.size())});
    Check(std::string(item.c_str(),item.size)==value);
}

struct Ops {
    static U Type() { return Lookup(kind ? 0x1535c30 : 0x1535bc8); }
    static U Element() { return Lookup(kind ? 0x1535b7c : 0x1535b04); }
    static void Begin(Vector& v) {
        Check(Word(Element()+8)==(kind ? 36u : 96u));
        Check(Call(kind ? 0x551140 : 0x550fe0,{P(&v)})==P(&v));
        Check(!v.begin && !v.end && !v.cap);
        Check(!Call(kind ? 0x551190 : 0x551030,{P(&v)}));
        if (kind) Check(Call(0x5511b0,{P(&v)}) && Call(0x5521d0)==Element());
    }
    static void Sample(U p,U code,bool fill) {
        if (kind) {
            auto& item=*reinterpret_cast<anim32::Entry*>(p);
            auto* target=code&1 ? &raw : nullptr;
            Text(item.name,code,0,fill);
            if (fill) {
                item.weight=int(code);
                item.raw=target;
            }
            Check(item.weight==int(code) && item.raw==target);
        } else {
            auto& item=*reinterpret_cast<anim32::Event*>(p);
            auto owner=code&1 ? P(&raw.events) : 0;
            Text(item.first,code,0,fill);
            Text(item.second,code,1,fill);
            if (fill) {
                item.trigger=code%4;
                item.direction=code%3;
                item.command=code%5;
                item.time=code+0.25f;
                item.owner=owner;
                item.i1=int(code);
                item.i2=~int(code);
                item.v[0]=float(code);
                item.v[1]=-float(code);
                item.v[2]=1.25f;
            }
            Check(item.trigger==int(code%4) && item.direction==int(code%3) && item.command==int(code%5));
            Check(item.time==code+0.25f && item.owner==owner);
            Check(item.i1==int(code) && item.i2==~int(code));
            Check(item.v[0]==float(code) && item.v[1]==-float(code) && item.v[2]==1.25f);
        }
    }
    static void Resize(Vector& v,U n) {
        if (kind) Call(0x551b30,{0,0,0,0,P(&v)},{n});
        else Call(0x551850,{},{P(&v),n});
    }
    static void Copy(Vector& dest,const Vector& src) {
        Check(Call(kind ? 0x5548f0 : 0x5546d0,{},{P(&dest),P(&src)})==P(&dest));
    }
    static void Assign(Vector& dest,const Vector& src) {
        if (kind) Check(Call(0x5549a0,{},{P(&dest),P(&src)})==P(&dest));
        else Check(Call(0x554780,{P(&dest)},{P(&src)})==P(&dest));
    }
    static void Swap(Vector& a,Vector& b) {
        auto addr=trial%4==1 ? (kind ? 0x553dc0 : 0x553cf0) : (kind ? 0x554300 : 0x5542b0);
        U first=a.begin,second=b.begin;
        Call(addr,{P(&a),0,P(&b)});
        Check(a.begin==second && b.begin==first);
        Call(addr,{P(&a),0,P(&a)});
        Check(a.begin==second);
    }
    static void Reserve(Vector& v,U count) {
        Call(kind ? 0x552810 : 0x552230,{0,P(&v)},{count});
        Check(Call(kind ? 0x553040 : 0x552b80,{0,P(&v)})>=count);
    }
    static void Destroy(Vector& v) {
        if (trial%5==3) Call(kind ? 0x554b80 : 0x554b40,{P(&v)});
        if (kind) Call(trial%2 ? 0x551150 : 0x551bb0,{0,0,0,0,P(&v)});
        else Call(trial%2 ? 0x550ff0 : 0x551910,{0,0,0,0,P(&v)});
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
            if (pass) Call(kind ? 0x554270 : 0x554210,{0,0,0,0,P(copy)});
            else Check(Call(Slot(t,2),{0,P(copy)},{0})==P(copy));
            Check(copy[0]==0x131f4a4);
        }
    }
    static void Placement(U src,U code) {
        for (int pass=0;pass<4;++pass) {
            alignas(8) U object[24]{};
            U dest=P(object);
            if (kind) Call(pass==0 ? 0x555b90 : 0x555ed0,{0,0,0,0,dest,src});
            else if (pass==0) Call(0x555b70,{src,0,0,0,dest});
            else Call(0x555e50,{0,0,0,0,dest},{src});
            Sample(dest,code,false);
            const U drop[]={0x555b80,0x555ec0,0x555f60,0x5521f0};
            const U dropEntry[]={0x555ba0,0x555f30,0x555f70,0x552200};
            Call(kind ? dropEntry[pass] : drop[pass],{dest,0,0,0,dest,dest});
        }
        Vector copy;
        if (kind) Call(0x5529d0,{P(&copy),src});
        else Call(0x552400,{P(&copy)},{src});
        Check(copy.end-copy.begin==Word(Element()+8));
        Sample(copy.begin,code,false);
        Destroy(copy);
    }
    static void Verify(const Vector& v,U i,U p) {
        Check(Call(kind ? 0x551190 : 0x551030,{P(&v)})==Count());
        Check(Call(kind ? 0x5511d0 : 0x551050,{i,P(&v)})==p);
        if (kind) Check(!Call(0x5511b0,{P(&v)}) && Call(0x5511e0,{i,P(&v)})==p);
        else Check(Call(0x5523f0,{i,P(&v)})==p);
        U ref[2]{};
        Check(Call(kind ? 0x553c40 : 0x553c10,{p,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==p && ref[1]==Element());
        U first=0,last=0,cur=0;
        auto edges=trial%2 ? (kind ? 0x554b60 : 0x554b20) : (kind ? 0x553060 : 0x552ba0);
        Call(edges,{P(&first),P(&v)});
        Call(edges+16,{P(&last),P(&v)});
        Check(first==v.begin && last==v.end);
        Call(kind ? 0x553530 : 0x553510,{P(&cur),i},{P(&first)});
        Check(cur==p);
        Check(Call(kind ? 0x5536f0 : 0x5536a0,{P(&cur),0,P(&first)})==i);
        Check(Call(kind ? 0x553710 : 0x5536c0,{P(&cur),0,P(&last)}));
        Check(Call(kind ? 0x556310 : 0x5562f0,{P(&cur)})==p);
        Call(kind ? 0x556320 : 0x556300,{P(&cur)});
        Check(cur==p+Word(Element()+8));
        U second=0;
        Call(kind ? 0x553720 : 0x5536d0,{P(&second),first});
        Call(kind ? 0x5536e0 : 0x553690,{P(&second),i});
        Check(Call(kind ? 0x5564e0 : 0x5564c0,{P(&second)})==p);
        Call(kind ? 0x5564f0 : 0x5564d0,{P(&second)});
        Check(Call(kind ? 0x553770 : 0x553740,{P(&cur),0,P(&second)}));
        Call(kind ? 0x553750 : 0x553680,{P(&second),first});
        Call(kind ? 0x553760 : 0x553730,{P(&second),i+1});
        Check(second==cur);
    }
    static void SaveExtra(U a,U p,U owner) {
        if (trial%2) Check(Call(kind ? 0x553e10 : 0x553d40,{0,0,0,0,0,a},{p,owner})==a);
        else Call(kind ? 0x5545d0 : 0x554560,{},{a,p,owner});
    }
    static void LoadExtra(U a,U p,U blank) {
        if (trial%2) Check(Call(kind ? 0x553d80 : 0x553cb0,{a},{p,blank})==a);
        else Call(kind ? 0x5545a0 : 0x554530,{0,0,0,0,a},{p,blank});
    }
};

static void EventPointers() {
    anim32::Event sample[15]{};
    for (U pass=0;pass<2;++pass) {
        auto* collection=static_cast<anim32::Events*>(std::calloc(1,sizeof(anim32::Events)));
        Check(Call(0x54fd50,{},{P(collection)})==P(collection));
        auto& v=collection->groups[0];
        Check(Call(0x551060,{P(&v)})==P(&v));
        if (pass) Check(Call(0x551a60,{0,0,0,0,16,P(&v)})&255);
        for (U i=0;i<14;++i) {
            auto* item=sample+i;
            Call(0x5510a0,{P(&v),0,0,0,0,P(&item)});
        }
        Check(Call(0x5519c0,{0,P(&v)})==14 && Call(0x551980,{P(&v)})>=14);
        U item=P(sample+14),pos=0;
        Check(Call(0x5519d0,{0,0,P(&item),0,0,P(&v)},{P(&pos),P(v.begin+3)})==P(&pos));
        Check(pos==P(v.begin+3) && Word(pos)==item);
        Check(Call(0x551a10,{},{P(&v),P(&pos),P(v.begin+4),P(v.begin+8)})==P(&pos));
        Check(pos==P(v.begin+4) && Word(pos)==P(sample+7));
        U first=0,last=0;
        Call(0x5519a0,{P(&first),P(&v)});
        Call(0x5519b0,{P(&last),P(&v)});
        Check(first==P(v.begin) && last==P(v.end));
        Check(Call(0x552b60,{P(&last),P(&first)})==11);
        U it=0,other=0;
        Call(0x552b40,{P(&it),first});
        Call(0x552b50,{P(&other),P(&it)},{3});
        Check(Word(other)==item);
        Call(0x553670,{P(&it),3});
        Check(Call(0x553500,{P(&it),0,P(&other)}));
        Call(0x5534f0,{P(&it),first});
        Check(it==first);
        for (U cursor=first;Call(0x552b70,{P(&cursor),0,P(&last)});Call(0x5534e0,{P(&cursor),1})) {
            auto* p=reinterpret_cast<anim32::Event*>(Call(0x556500,{cursor}));
            Check(p>=sample && p<sample+15);
            std::printf("%u ",unsigned(p-sample));
        }
        std::puts("");
        Call(0x5510e0,{},{P(&v)});
        Check(v.begin==v.end);
        Call(pass ? 0x551ab0 : 0x551070,{0,0,0,0,P(&v)});
        Check(!v.begin && !v.end && !v.cap);
        Call(0x554250,{P(collection)});
    }
}

static void Helpers() {
    Check(Call(0x551120)==Lookup(0x1535b54) && Call(0x5511f0)==Lookup(0x1535ba0));
    Check(Call(0x5521b0)==Lookup(0x1535b2c));
    U simulation[0x928/4]{},stream[625]{};
    U saved=Word(0x18ca52c);
    Word(0x18ca52c)=P(simulation);
    simulation[0x924/4]=P(stream);
    Check(Call(0x556520)==P(simulation) && Call(0x556510,{P(simulation)})==P(stream));
    Word(0x18ca52c)=saved;
}
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    anim32::Register();
    rules32::Rules rules(0xa4);
    raw.Make(rules,"sample");
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 384;
    Helpers();
    EventPointers();
    for (U k=0;k<2;++k) Cases<Driver<Ops>,2>(n,"animvec32.tmp",k);
    Call(0x550220,{0,P(&raw)},{0});
    for (U fn:{0x109e240u,0x109e270u,0x109e2a0u,0x109e300u,0x10a1950u}) Call(fn);
}
