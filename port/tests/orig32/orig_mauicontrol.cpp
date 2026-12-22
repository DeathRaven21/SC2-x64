#include "maui_control.h"
#include "entity_catch.h"
#include "../mauicontrol_fixture.h"

namespace mauitest {
using namespace maui32;
static void __cdecl Log(const char* fmt,...) {
    char text[512];
    va_list ap;
    va_start(ap,fmt);
    std::vsnprintf(text,sizeof(text),fmt,ap);
    va_end(ap);
    TraceLog(text);
}
struct Original : State {
    U controls[4][0x140/4]{};
    U At(U i) { return P(controls[i]); }
    U Id(U p) {
        for (U i=0;i<4;++i) if (p==At(i)) return i+1;
        return 0;
    }
    void Build(U n) {
        for (U i=0;i<4;++i) {
            char key[]{char('a'+i),0};
            U c=At(i);
            Construct(c,key,i?At(i==3?1:0):0,key);
            if (!i) {
                Root(c);
                Word(c+0xfc)=17;
                Byte(c+0xea)=n&1;
            }
            Check(Word(c+0xfc)==17 && Word(c+0x100)==At(0));
            Word(c+0xd4)=Bits(float(int((i+n)%3)-1));
            Byte(c+0x110)=bool(n&(1u<<(i+4)));
            Call(0x983d60,{0,c});
            Byte(c+0xe8)=0;
        }
    }
    void Focus(U n) {
        const U axis=n&1;
        U local[20]{};
        U first=axis?Call(0xefe00e,{},{5*20}):P(local);
        for (U i=0;i<3;++i) Global(reinterpret_cast<U*>(first+i*20),"a");
        U refs[]{first,first+60,first+(axis?100u:80u),P(local)};
        Call(0x9881a0,{0,0,0,0,P(refs)});
        Check(refs[0]==P(local) && refs[1]==refs[0]);
        Call(0x984050,{0,At(0)},{0,0});
        Call(0x983840,{0,At(0)});
        Call(0x983840,{0,At(1)});
        std::printf(" %u",Call(0x984920,{0,At(1)},{axis})&255);
        U v[4]{};
        Check(Call(0x9846a0,{0,At(1)},{P(v),axis})==P(v));
        for (auto x:v) std::printf(" %08x",x);
        Call(0x9849d0,{0,At(1)},{axis,Bits(-1.25f)});
        Call(0x984a80,{0,At(1)},{axis,Bits(2.5f)});
        Call(0x984b30,{0,At(1)},{axis,Bits(-2.5f)});
        Call(0x984650,{0,At(1)},{axis});
        Call(0x984650,{0,At(2)},{U(bool(n&2))});
        Call(0x984670,{0,At(1)});
        Check(Word(0x18ec0c0)==At(2)+4 && Byte(0x1526a1d)==bool(n&2));
        Call(0x984670,{0,At(2)});
        Check(!Word(0x18ec0c0) && Byte(0x1526a1d));
        Call(0x9844d0,{0,At(3)});
        Call(0x984430,{0,At(3)});
        Call(0x984550,{0,At(3)});
        Check(Word(0x18ebfdc)==At(1)+4);
        Call(0x984550,{0,At(1)});
        Call(0x984550,{0,At(0)});
        Check(!Word(0x18ebfdc));
    }
    void Dump() {
        for (U p=At(0);p;p=Call(0x983d70,{0,p,At(0)})) {
            U text[7]{};
            Check(Call(0x97b620,{p,0,0,0,P(text)})==P(text) && text[5]<=15);
            U flags=(Call(0x9840c0,{0,p})&255)|(Call(0x984160,{0,p})&255)<<1|
                Byte(p+0xe8)<<2|Byte(p+0xec)<<3|Id(Word(p+0x3c))<<4;
            Trace(reinterpret_cast<const char*>(text+1),flags,Word(p+0xf8),Float(Word(p+0xd4)));
        }
    }
    void Change(U n,float alpha,float fade) {
        Call(0x984060,{0,At(0)},{U(bool(n&8))});
        Call(0x984110,{0,At(1)},{U(bool(n&16)),U(bool(n&32))});
        Call(0x9837d0,{At((n&64)?2:1),0,At(3)});
        U text[4]{};
        std::memcpy(text,"renamed",7);
        Call(0x97b650,{0,At(1)},{0,text[0],text[1],text[2],text[3],7,15});
        Call(0x982fc0,{0,At(2)},{Bits(fade)});
        Call(0x982f60,{0,At(2)},{Bits(alpha)});
        Call(0x982f60,{0,At(3)},{Bits(alpha)});
        Call(0x982fc0,{0,At(3)},{Bits(fade)});
        Dump();
        Call(0x984640,{0,At(1)});
        Call(0x984630,{0,At(2)});
        Call(0x984410,{0,At(0)},{Bits(.125f)});
        Call(0x9842a0,{At(3),At(0)});
        U ev[15]{1};
        ev[14]=14;
        Call(0x984270,{0,At(3)},{P(ev)});
    }
    U Pick(float x,float y) {
        return Id(Call(0x9841e0,{0,0,0,0,0,At(0)},{Bits(x),Bits(y)}));
    }
    void End(U n) {
        if (n&128) Call(0x983e30,{At(1)});
        Call(0x983dc0,{0,At(0)});
        for (U i=4;i-->0;) {
            U p=At(i);
            Check(Byte(p+0xec) && !Word(p+0x3c) && Word(p+0x40)==p+0x40);
            if (i) {
                Call(0x983780,{p+0x34});
                Check(Word(p+0x34)==p+0x34 && Word(p+0x38)==p+0x34);
            }
            Delete(p);
        }
    }
};
void Descriptors(U type) {
    U temp[0x78/4]{};
    Call(0xb5cb00,{0,P(temp)});
    temp[0]=Word(type);
    Check(Call(0x9833e0,{0,P(temp)},{0})==P(temp));
    Call(0x41f430,{},{P(temp)});
    temp[0]=Word(0x18ea580);
    Check(Call(0x983230,{0,P(temp)},{0})==P(temp));
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x983220)),"EMauiScrollAxis"));
    U axis=1;
    for (U p:{P(&axis),0u}) {
        U ref[2]{};
        Check(Call(0x988e20,{p,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==p && ref[1]==0x18ea580);
    }
    U child[15]{},head[2]{P(child+13),P(child+13)};
    child[13]=child[14]=P(head);
    Check(Call(0x988010,{P(head)})==P(child));
    Check(head[0]==P(head) && head[1]==P(head) && child[13]==P(child+13) && child[14]==P(child+13));
    entitycatch32::CheckHandler(0x144fcb4,0x988996,0x98895c);
    entitycatch32::CheckHandler(0x144fbd4,0x988e04,0x988dcd,-24);
    entitycatch32::CheckHandler(0x144fb64,0x989056,0x98901c);
    entitycatch32::CheckHandler(0x144faf4,0x989274,0x98923f);
}
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare();
    Call(0xb661b0);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&mauitest::Log));
    auto type=bvser32::Lookup(0x156813c);
    mauitest::Check(type==0x18ea5f8 && bvser32::Word(type+8)==0x130);
    mauitest::Check(!std::strcmp(reinterpret_cast<char*>(Call(0x9833d0)),"CMauiControl"));
    mauitest::Descriptors(type);
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    maui32::Finish();
    return status;
}
