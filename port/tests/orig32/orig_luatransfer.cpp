#include "script_state.h"
#include "bvser.h"
#include "../luatransfer_fixture.h"
namespace transfer {
using namespace bvser32;
static U type;
struct Object {
    U v[5]{};
    ~Object() { Call(0x422870,{0,P(v)}); }
    int Tag() { return v[0] ? int(Call(0x50d8a0,{0,P(v)})) : -1; }
    U Payload() { return v[2]+12; }
};
struct Text {
    U raw[7]{};
    std::string Bytes() const {
        const auto* p=raw[6]<16 ? reinterpret_cast<const char*>(raw+1) : reinterpret_cast<const char*>(raw[1]);
        return {p,raw[5]};
    }
    ~Text() { Call(0x4034a0,{0,P(raw)}); }
};
struct Stream {
    U vt=0,rs=0,rp=0,re=0,ws=0,wp=0,we=0,views[8]{};
    explicit Stream(U size) { Call(0xb81f30,{0,size},{P(this)}); }
    ~Stream() { Call(0x509fb0,{},{P(this)}); }
    std::string Bytes() const { return {reinterpret_cast<const char*>(ws),wp-ws}; }
};
struct External {
    U vt=0,slots[6]{};
    Queue q;
    static U __thiscall Read(External* e,char* dst,U n) { return e->q.Read(dst,n); }
    static void __thiscall Undo(External* e,int byte) { e->q.Undo(byte); }
    static bool __thiscall Write(External* e,const char* src,U n) { return e->q.Write(src,n); }
    External() {
        static U funcs[]={0,0,0,P(reinterpret_cast<void*>(Read)),0,P(reinterpret_cast<void*>(Undo)),0,
                          P(reinterpret_cast<void*>(Write))};
        vt=P(funcs);
    }
};
static std::string Encode(Object& o) {
    Text s;
    Check(Call(0x509eb0,{},{P(&s),P(&o)})==P(&s));
    return s.Bytes();
}
static void Show(Object& o,Object& v) {
    int tag=o.Tag();
    std::printf("%d ",tag);
    if (tag==4) std::printf("%u ",Word(o.v[2]));
    if (tag>=5) std::printf("%d ",o.v[2]==v.v[2]);
    if (tag==7) {
        auto* name=reinterpret_cast<Text*>(o.Payload()+4);
        Bytes(name->Bytes());
    }
    Bytes(Encode(o));
}
struct VM {
    script32::State source,dest;
    U L=source.Get();
    void Run(const std::string& code) {
        Check(!source.Run(code.c_str()) && source.Top()==0);
    }
    void Test(unsigned i) {
        Object value;
        if (i%24==23) {
            Call(0x509240,{0,type},{L});
            U data=Word(Word(L+0x20)-4)+12;
            const std::string name="fixture-event-with-a-long-name-"+std::to_string(i);
            Call(0x405770,{0,data+4},{P(name.data()),U(name.size())});
        } else Call(0x46f8c0,{},{L,P("v")});
        Call(0x46f450,{0,P(&value)},{P(source.wrapper),U(-1)});
        Call(0x426690,{},{L,1});
        Stream stream(1+i%11);
        auto complete=Call(0x509cb0,{},{P(&value),P(&stream)})&255;
        std::printf("%u ",complete);
        Text encoded;
        Check(Call(0x509eb0,{},{P(&encoded),P(&value)})==P(&encoded));
        Check(stream.Bytes()==encoded.Bytes());
        Bytes(encoded.Bytes());
        std::printf("%u ",Call(0x509930,{0,0,0,0,P(&stream)}));
        Object fromStream,fromText,same,cross;
        Check(Call(0x509990,{},{P(&fromStream),P(&stream),P(dest.wrapper)})==P(&fromStream));
        std::printf("%u %u ",stream.rp-stream.rs,Call(0x509930,{0,0,0,0,P(&stream)}));
        Check(Call(0x50a060,{0,P(&encoded)},{P(&fromText),P(dest.wrapper)})==P(&fromText));
        Check(Call(0x509670,{},{P(&same),P(&value),P(source.wrapper)})==P(&same));
        Check(Call(0x509670,{},{P(&cross),P(&value),P(dest.wrapper)})==P(&cross));
        for (auto* item:{&fromStream,&fromText,&same,&cross}) Show(*item,value);
        External e;
        Check((Call(0x509cb0,{},{P(&value),P(&e)})&255)==complete && e.q.data==encoded.Bytes());
        Object external;
        Call(0x509990,{},{P(&external),P(&e),P(dest.wrapper)});
        Check(Encode(external)==Encode(fromStream));
        e.q.Print();
        for (auto name:{"1","2","3","4","5","6"}) Call(0xecf870,{},{L,P(name)});
        Call(0x50d8d0,{},{L,U(Index(i))});
        for (U n=0;n<6;++n) std::putchar(*reinterpret_cast<char*>(Word(Word(L+0x24)+8*n+4)+8));
        Call(0x426690,{},{L,6});
        if (i%24==23) {
            for (auto* obj:{&cross,&value}) {
                Check(obj->Tag()==7 && Word(obj->Payload()-4)==type);
                Call(Word(type+0x5c),{},{obj->Payload()});
                Word(obj->Payload()-4)=0;
            }
        }
        Check(source.Top()==0 && dest.Top()==0);
    }
};
} // namespace transfer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    Call(0x1066b30);
    transfer::type=bvser32::Lookup(0x15324c0);
    return transfer::Run<transfer::VM>(argc,argv);
}
