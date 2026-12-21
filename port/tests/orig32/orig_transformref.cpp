#include "bvser.h"
#include "../transformref_fixture.h"

namespace transforms {
using namespace bvser32;
static U types[3];
static const char* Name(U t) { return reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})); }

void Setup() {
    Redirect();
    for (U f:{0xb5e800,0x51c3f0,0x51c5f0,0x10671e0}) Call(f);
    for (U f:{0x51c940,0x51c970,0x51ebb0,0x51c9a0,
              0x51cc90,0x51ccc0,0x51ec10,0x51ccf0,
              0x522030,0x522060,0x5220c0,0x522090}) Call(f);
    for (U f:{0x1067040,0x1067060,0x10670a0,0x10670c0,0x1067310,0x1067330}) Call(f);
    types[0]=Lookup(0x152f31c);
    types[1]=Lookup(0x1532bf0);
    types[2]=Lookup(0x152f2fc);
    for (int phase=0;phase<2;++phase) {
        if (phase) Call(0xb661b0);
        for (U t:types) {
            std::printf("%s %d %d %d %d",Name(t),Word(t+8),Word(t+12),Word(t+28)!=0,Word(t+20)!=0);
            for (U p=Word(t+0x3c);p!=Word(t+0x40);p+=0x14)
                std::printf(" %s.%s.%d",reinterpret_cast<const char*>(Word(p)),Name(Word(p+4)),Word(p+8));
            std::puts("");
        }
    }
    struct Four { float v[4]; };
    for (U f:{0x51c9d0,0x51ca10}) {
        U p=Call(f);
        if (p!=Call(f)) std::abort();
        floats::Print(*reinterpret_cast<const Four*>(p));
    }
    const U add[]{0x51c870,0x51cbc0,0x521fe0};
    const U destroy[]{0x51c830,0x51cb80,0x521fa0};
    for (unsigned i=0;i<3;++i) {
        for (bool deleting:{false,true}) {
            U t[25]{};
            Call(0xb5cb00,{0,P(t)});
            Call(add[i],{P(t)});
            if (t[16]-t[15]!=(i==2 ? 40u : 80u)) std::abort();
            if (deleting) Call(Slot(types[i],2),{0,P(t)},{0});
            else Call(destroy[i],{0,0,0,0,P(t)});
            if (t[15] || t[16] || t[17]) std::abort();
        }
    }
}
void Save(FILE* f,const Values& source,unsigned type,unsigned mode) {
    Writer a(f);
    U t=types[type];
    auto* p=const_cast<Values*>(&source);
    if (mode==1) Call(Word(t+0x14),{},{P(&a),P(p),0,0});
    else if (type==1 && mode==2) Call(0x5222d0,{0,0,0,0,0,P(&a)},{P(p),0});
    else if (type==1 && mode==3) Call(0x522340,{},{P(&a),P(p),0});
    else a.Write(t,p);
}
void Load(FILE* f,Values& target,unsigned type,unsigned mode) {
    Reader a(f);
    U t=types[type];
    if (mode==1) Call(Word(t+0x1c),{},{P(&a),P(&target),0,0});
    else if (type==1 && mode==2) Call(0x522290,{P(&a)},{P(&target),0});
    else if (type==1 && mode==3) Call(0x522310,{0,0,0,0,P(&a)},{P(&target),0});
    else a.Read(t,&target);
}
void Finish() {
    for (U f:{0x109c910,0x109c8b0,0x109c6d0,0x109c670,0x109c640,0x109c5e0}) Call(f);
}
} // namespace transforms

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return transforms::Run(argc,argv,"transformref32.tmp");
}
