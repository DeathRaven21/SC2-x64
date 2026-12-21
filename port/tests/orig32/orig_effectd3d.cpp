#include "effect_layout.h"
#include "../effectd3d_fixture.h"
using namespace fx;

static U& At(U a) { return *reinterpret_cast<U*>(a); }
static U Virtual(U p, U slot, std::initializer_list<U> args={}) {
    return Call(At(At(p)+slot*4),{0,p},args);
}
struct Control { U vf=0, refs=1, weak=2; };
struct Shared {
    U p=0, control=0;
    U Invoke(U i, std::initializer_list<U> args={}) const { return Virtual(p,i,args); }
    char* Name() const { return reinterpret_cast<effect32::String*>(Invoke(1))->Text(); }
    void Drop() { Call(0xb98180,{P(this)}); }
};
struct String : effect32::String {
    explicit String(const char* s) : effect32::String{} {
        capacity=15;
        Call(0x405770,{0,P(this)},{P(s),U(std::strlen(s))});
    }
    ~String() { if (capacity>=16) std::free(ptr); }
};

static void __thiscall Before(void*) { Emit('['); }
static void __thiscall After(void*) { Emit(']'); }
static void __thiscall BeforeTexture(void*) { Emit('T'); }
static Shared* __thiscall Manager(void*, Shared* out) {
    static U state[]{0,P(&manager)};
    Emit('H');
    *out={P(state),0};
    return out;
}
static void SetupDevice() {
    static U slots[61]{};
    slots[4]=P((void*)BeforeTexture);
    slots[8]=P((void*)Manager);
    slots[59]=P((void*)Before);
    slots[60]=P((void*)After);
    static U table=P(slots);
    At(0x18f3238)=P(&table);
}

static void Defaults() {
    U a[30]{}, b[28]{};
    Call(0xba46f0,{},{P(a)});
    Call(0xbb6140,{},{P(b)});
    Check(!a[29] && !b[27]);
    reinterpret_cast<effect32::Context*>(a+3)->Dump();
    reinterpret_cast<effect32::Context*>(b+1)->Dump();
    Virtual(P(a),0,{0});
    Virtual(P(b),0,{0});
}
static void Annotations(Shared obj,U first,const char* name) {
    String key(name), s("original");
    U b=1, i=~0u, f=floats::Bits(-1.f);
    Scalar('b',obj.Invoke(first,{P(&b),P(&key)})&255); Scalar('B',b);
    Scalar('i',obj.Invoke(first+1,{P(&i),P(&key)})&255); Scalar('I',i);
    Scalar('f',obj.Invoke(first+2,{P(&f),P(&key)})&255); Scalar('F',f);
    Scalar('s',obj.Invoke(first+3,{P(&s),P(&key)})&255); std::printf("(%s)",s.Text());
}
static void Technique(Shared t, const char* k, bool ten) {
    std::printf("(%s)",t.Name());
    U active=t.p+(ten ? 0x28 : 0x30);
    Check(!(At(active)&255));
    Scalar('b',t.Invoke(2));
    Check((At(active)&255)==1);
    t.Invoke(4,{index});
    t.Invoke(6);
    t.Invoke(5);
    t.Invoke(3);
    Check(!(At(active)&255));
    Annotations(t,7,k);
}

static void Array(Shared v, U slot, bool ten) {
    if (!ten) {
        v.Invoke(slot,{count,P(values)});
        return;
    }
    // The two D3D10 methods pass the address of argument 2 to the driver.
    // Put all 80 input words there under call_orig's control, so the probe
    // never reads outside the supplied stack arguments. The first word
    // remains a valid pointer for the matrix setter's raw fallback.
    U args[81]{count,P(values)};
    std::memcpy(args+2,values+1,sizeof values-sizeof(float));
    Regs regs{0,v.p};
    call_orig(At(At(v.p)+4*slot),&regs,args,81);
}

static void Variable(Shared v,const char* k,bool ten) {
    std::printf("(%s)",v.Name());
    v.Invoke(19,{index});
    Scalar('x',At(v.p+4)&255);
    Scalar('z',v.Invoke(2));
    v.Invoke(12,{trial&1});
    v.Invoke(11,{U(number)});
    v.Invoke(10,{floats::Bits(value)});
    v.Invoke(8,{P(values)});
    v.Invoke(6,{P(values)});
    v.Invoke(7,{count,P(values)});
    Array(v,14,ten);
    Array(v,13,ten);
    v.Invoke(9,{P(values),bytes%sizeof values});
    v.Invoke(5,{0,0});
    v.Invoke(4,{0,0});
    v.Invoke(3,{0,0});
    {
        U texture[28]{ten ? 0x13a7ca0u : 0x13a7794u}, rt[16]{}, cube[12]{};
        texture[0x38/4]=trial%5;
        texture[ten ? 0x60/4 : 0x58/4]=ten ? P(&texView) : P(&tex9);
        rt[ten ? 0x2c/4 : 0x28/4]=ten ? P(&targetView) : P(&render9);
        cube[0x10/4]=P(&cube9);
        Control ref;
        ref.refs=4;
        v.Invoke(5,{P(texture),P(&ref)});
        v.Invoke(4,{P(rt),P(&ref)});
        v.Invoke(3,{P(cube),P(&ref)});
        Check(ref.refs==1);
    }
    Annotations(v,15,k);
}

static void EffectCase(const effectctx::Sample& s, bool ten) {
    effect32::Buffer data{};
    Call(0xb5abb0,{0,s.length},{P(&data),P(s.data)});
    effect32::Context base{}, input{};
    base.Init();
    Call(0xb97f50,{},{P(&input),s.flag,P(s.name),P(s.path),P(&data),P(&base.macros),0});
    input.Add(s.path,s.name);
    base.Drop();
    Call(0xb98180,{P(&data)});
    U object[30]{}, p=P(object);
    Control ref;
    Call(ten ? 0xbb61b0 : 0xba4770,{},{p,P(&input),ten ? P(&effect10) : P(&effect9)});
    Check(object[0]==(ten ? 0x13a7b80u : 0x13a73c0u));
    if (!ten) {
        object[1]=p;
        object[2]=P(&ref);
        Check(Call(0xba4e20,{p})==P(&effect9));
    }
    auto c=reinterpret_cast<effect32::Context*>(Virtual(p,1));
    c->Dump();
    Scalar('o',input.bytes.Owners());
    Virtual(p,6);
    Virtual(p,5);
    Shared t, v;
    Virtual(p,4,{P(&t),P(s.name)});
    Technique(t,s.path,ten);
    Virtual(p,3,{P(&v),P(s.path)});
    Variable(v,s.name,ten);
    struct { U proxy; Shared *begin,*end,*cap; } all{};
    Virtual(p,2,{P(&all)});
    Virtual(p,2,{P(&all)});
    Scalar('n',all.begin ? U(all.end-all.begin) : 0);
    for (auto i=all.begin; i!=all.end; ++i) std::printf("(%s)",i->Name());
    if (all.begin!=all.end) Technique(all.end[-1],s.name,ten);
    while (all.begin!=all.end) (--all.end)->Drop();
    std::free(all.begin);
    Check(ref.refs==1);
    if (trial&1) {
        Call(ten ? 0xbb6580 : 0xba4da0,{0,p});
        c->Dump();
    }
    ref.refs=0;
    Virtual(p,0,{0});
    if (ten) {
        Technique(t,s.name,ten);
        v.Invoke(10,{floats::Bits(value)});
    } else t.Invoke(6);
    v.Drop();
    t.Drop();
    if (!ten) Check(ref.weak==1);
    input.Drop();
}

static void PoolCase(const effectctx::Sample& s) {
    U obj[11]{}, p=P(obj);
    Control ref;
    Call(0xba4e30,{},{p,P(s.name),P(&pool)});
    obj[8]=p;
    obj[9]=P(&ref);
    auto* label=reinterpret_cast<effect32::String*>(obj+1);
    std::printf("(%s)",label->Text());
    Check(Call(0xba50d0,{p})==P(&pool));
    Call(0xba4f90,{0,0,0,0,p},{P(s.path),P(&pool)});
    std::printf("(%s)",label->Text());
    Shared v;
    Virtual(p,1,{P(&v),P(s.name)});
    Variable(v,s.path,false);
    U store=At(v.p+0x24);
    Check(At(store)==0x13a756c);
    D3DXPARAMETER_DESC d{};
    d.Bytes=bytes;
    U marker=index;
    Virtual(store,15,{0,P(&marker)});
    Virtual(store,16,{0,P(&d)});
    Scalar('g',marker);
    Scalar('d',d.Bytes);
    Scalar('b',Virtual(store,12,{0}));
    Scalar('i',Virtual(store,13,{0}));
    Scalar('f',floats::Bits(float(CallF(At(At(store)+14*4),{0,store},{0}))));
    Check(ref.refs==1);
    if (trial&1) Call(0xba4fd0,{0,0,0,0,p});
    ref.refs=0;
    Virtual(p,0,{0});
    v.Invoke(12,{1});
    Scalar('Z',v.Invoke(2));
    v.Drop();
    Check(ref.weak==1);
}
#include "../effectd3d_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
