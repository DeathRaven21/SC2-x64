#include "bvser.h"
#include "../mathref_fixture.h"
namespace mathref {
using namespace bvser32;
static U types[8];
static const char* Name(U type) { return reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})); }
template<unsigned N> static void Constant(U function) {
    struct Value { float data[N]; };
    U p=Call(function);
    if (p!=Call(function)) std::abort();
    floats::Print(*reinterpret_cast<const Value*>(p));
}
void Setup() {
    Redirect();
    for (U f:{0xb5d550,0xb5e800,0x10671c0,0x10671e0,0x10672f0,0x1067200}) Call(f);
    const U constructors[]{0x1066e60,0x1066ec0,0x1066f20,0x1066f80,0x1066fe0,0x1067100,0x1067160,0x1067290};
    const U descriptors[]{0x1532b68,0x1532b90,0x1532bb0,0x1532bd0,0x152e0f8,0x1532c20,0x1532c3c,0x1532cdc};
    const U helpers[]{0x51ed30,0x51ed50,0x51ed70,0x51ed90,0,0x51edd0,0x51edf0,0x521410};
    for (unsigned i=0;i<8;++i) {
        Call(constructors[i]);
        Call(constructors[i]+0x20);
        types[i]=Lookup(descriptors[i]);
        if (helpers[i] && (Call(helpers[i])!=types[i] || Call(helpers[i])!=types[i])) std::abort();
    }
    for (int phase=0;phase<2;++phase) {
        if (phase) Call(0xb661b0);
        for (U t:types) {
            std::printf("%s %d %d %d %d",Name(t),Word(t+8),Word(t+12),Word(t+28)!=0,Word(t+20)!=0);
            for (U p=Word(t+0x3c);p!=Word(t+0x40);p+=0x14)
                std::printf(" %s.%s.%d",reinterpret_cast<const char*>(Word(p)),Name(Word(p+4)),Word(p+8));
            std::puts("");
        }
    }
    for (U type:types) {
        U t[25]{};
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(type);
        Call(Slot(type,9),{0,P(t)});
        if (t[2]!=Word(type+8)) std::abort();
        Call(Slot(type,2),{0,P(t)},{0});
        if (t[15] || t[16] || t[17]) std::abort();
    }
    Constant<2>(0x51c3b0);
    Constant<3>(0x51c6d0);
    Constant<4>(0x51d760);
    Constant<4>(0x51d7a0);
    Constant<16>(0x51fa40);
    std::puts("");
}
void Save(FILE* file,const Record& source,unsigned type,bool direct) {
    Writer out(file);
    U t=types[type];
    if (direct) Call(Word(t+20),{},{P(&out),P(&source),0,0});
    else out.Write(t,const_cast<Record*>(&source));
}
void Load(FILE* file,Record& target,unsigned type,bool direct) {
    Reader in(file);
    U t=types[type];
    if (direct) Call(Word(t+28),{},{P(&in),P(&target),0,0});
    else in.Read(t,&target);
}
void Finish() {
    for (U f:{0x109c820,0x109c790,0x109c700,0x109c550,0x109c4c0,0x109c430,0x109c3a0,0x109c310}) {
        Call(f+0x60);
        Call(f);
    }
}
} // namespace mathref
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return mathref::Run(argc,argv,"mathref32.tmp");
}
