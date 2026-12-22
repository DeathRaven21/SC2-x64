#include "console.h"
#include "classic_locale.h"
#include "../simconsole_fixture.h"
#include <algorithm>

namespace simcon {
using namespace console32;

struct Variable { U init,object,finish,type; };
static constexpr Variable vars[count]={
    {0x106c5c0,0x18d53c0,0x10a4ab0,0},
    {0x106c640,0x18d53fc,0x10a4b20,1},
    {0x106c6c0,0x18d5438,0x10a4b90,0},
    {0x106c740,0x18d5474,0x10a4c00,0},
    {0x106c7c0,0x18d54b0,0x10a4c70,0},
    {0x106c840,0x18d54ec,0x10a4ce0,1},
    {0x106c8c0,0x18d5528,0x10a4d50,0},
    {0x106c940,0x18d5564,0x10a4dc0,0},
    {0x106c9c0,0x18d55a0,0x10a4e30,0},
    {0x106dd50,0x18d697c,0x10a5ac0,0},
    {0x106ddd0,0x18d69b8,0x10a5b30,0},
    {0x1070d10,0x18d8b80,0x10a8400,0},
    {0x1070d90,0x18d8bbc,0x10a8470,0},
    {0x1074ae0,0x18da720,0x10a9f00,2},
    {0x1074b60,0x18da75c,0x10a9f70,2},
    {0x1076cc0,0x18dbf90,0x10ab650,0},
    {0x1076d40,0x18dbfcc,0x10ab6c0,0},
    {0x1076dc0,0x18dc008,0x10ab730,0},
    {0x1076e40,0x18dc044,0x10ab7a0,0},
    {0x1076ec0,0x18dc080,0x10ab810,0},
    {0x1076f40,0x18dc0bc,0x10ab880,0},
    {0x1078050,0x18dd01c,0x10ac8f0,0},
    {0x1078c50,0x18de2fc,0x10ad270,2},
    {0x1078cd0,0x18de338,0x10ad2e0,2},
    {0x1078d50,0x18de374,0x10ad350,2},
    {0x1078dd0,0x18de3b0,0x10ad3c0,2},
    {0x1079cf0,0x18deed0,0x10adbf0,0},
    {0x1079d70,0x18def0c,0x10adc60,0},
    {0x1079df0,0x18def48,0x10adcd0,0},
    {0x107a470,0x18df270,0x10ae510,2},
    {0x107aa40,0x18df6ec,0x10ae7e0,2},
    {0x107aac0,0x18df728,0x10ae850,0},
    {0x107c450,0x18e1928,0x10aed00,0},
    {0x107d940,0x18e2e1c,0x10af9e0,1},
    {0x107e210,0x18e3848,0x10b0680,0},
    {0x107e290,0x18e3884,0x10b06f0,0},
    {0x107e310,0x18e38c0,0x10b0760,1},
    {0x107e390,0x18e38fc,0x10b07d0,1},
    {0x107e7d0,0x18e3c0c,0x10b0e30,0},
    {0x107f2f0,0x18e4828,0x10b1410,0},
    {0x107f370,0x18e4864,0x10b1480,1},
    {0x107f3f0,0x18e48a0,0x10b14f0,3},
    {0x107f470,0x18e48dc,0x10b1560,2},
    {0x107f4f0,0x18e4918,0x10b15d0,4},
    {0x107fc00,0x18e4d10,0x10b1b70,0},
    {0x107fc80,0x18e4d4c,0x10b1be0,1},
    {0x107fd00,0x18e4d88,0x10b1c50,1},
    {0x107fd80,0x18e4dc4,0x10b1cc0,1},
    {0x1081b80,0x18e6b30,0x10b3cc0,0},
    {0x1082b20,0x18e7b90,0x10b5310,2},
    {0x1082ba0,0x18e7bcc,0x10b5380,1},
    {0x1082c20,0x18e7c08,0x10b53f0,0},
    {0x1082ca0,0x18e7c44,0x10b5460,2},
    {0x1082d90,0x18e7cfc,0x10b5580,2},
    {0x1082e10,0x18e7d38,0x10b55f0,0},
    {0x1082e90,0x18e7d74,0x10b5660,1},
    {0x1082f10,0x18e7db0,0x10b56d0,0},
    {0x1082f90,0x18e7dec,0x10b5740,2},
    {0x1083080,0x18e7ea4,0x10b5860,2},
    {0x1083100,0x18e7ee0,0x10b58d0,1},
    {0x1083180,0x18e7f1c,0x10b5940,0},
    {0x1083200,0x18e7f58,0x10b59b0,2},
    {0x1085230,0x18e9c00,0x10b8790,0},
    {0x10852b0,0x18e9c3c,0x10b8800,0},
    {0x1085330,0x18e9c78,0x10b8870,0},
    {0x10853b0,0x18e9cb4,0x10b88e0,0},
    {0x1085430,0x18e9cf0,0x10b8950,0},
    {0x10857a0,0x18e9fb0,0x10b8fe0,0},
    {0x1085820,0x18e9fec,0x10b9050,0},
};
static U extra[4][6]{};
static U types[5];
static U& W(U p) { return *reinterpret_cast<U*>(p); }
static U Slot(U p,U i) { return W(W(p)+i*4); }
static U Find(const char* name) {
    TempText text(name);
    return Call(0x861f70,{},{P(&text)});
}
static void __cdecl Capture(U,Args* args,U a,U b,U c) {
    std::vector<std::string> values;
    for (auto* p=args->begin;p!=args->end;++p) values.emplace_back(p->c_str(),p->size);
    Callback(a,b,c,values);
}
struct Original {
    U sim[0xac0/4]{},players[18]{};
    U Get() { return P(sim); }
    U& Field(U o) { return W(Get()+o); }
    Original() {
        Call(0xb7f3f0,{Get()+0x58});
        Field(0x948)=P(players);
        stats32::Init(*reinterpret_cast<Text*>(players+1),"alpha");
        stats32::Init(*reinterpret_cast<Text*>(players+10),"a player with a long name");
    }
    ~Original() {
        for (U i:{1,10}) Call(0x4034a0,{0,P(players+i)});
        for (U p=Field(0x9fc);p!=Field(0xa00);p+=4)
            if (U v=W(p)) Call(Slot(v,0),{0,v},{1});
        Call(0x880290,{0,0,0,0,Get()+0x9f8});
        Check(!Field(0x9fc) && !Field(0xa00) && !Field(0xa04));
        for (U offset:{0x90c,0xaac}) if (Field(offset)) Call(0xbbc8a0,{},{Field(offset)});
    }
    static void Init() {
        const U ctors[]{0xb5e520,0xb5d550,0xb5e800,0xb5dbb0,0xb5ea60};
        const U desc[]{0x152f59c,0x152f56c,0x151d864,0x152f590,0x152f5a8};
        for (U i=0;i<5;++i) {
            Call(ctors[i]);
            types[i]=Call(0xb5c4a0,{},{desc[i]});
            Check(types[i]!=0);
        }
        Check(!Find("missing"));
        for (auto& v:vars) Call(v.init);
        Check(W(0x18ca51c)==count);
        U base[2]{};
        Call(0x62ac10,{P(base),P("base")});
        Check(base[0]==0x1362c1c);
        Call(0x62ac20,{0,P(base)});
        Check(Call(0x62ac30,{0,P(base)},{0})==P(base));
    }
    static void AddExtra() {
        Call(0x631a90,{P("LocalBool"),1},{P(extra[0]),1});
        Call(0x631af0,{P("LocalInt"),1},{P(extra[1]),U(-5)});
        Call(0x705df0,{P("LocalFloat"),P(extra[2])},{floats::Bits(1.75f)});
        Call(0x861d70,{0,1,0,0,P(extra[3])},{P("SimCall")});
        extra[3][0]=0x13672bc;
        extra[3][3]=P(reinterpret_cast<void*>(&Capture));
        Check(!Call(Slot(P(extra[3]),1),{0,P(extra[3])}) && Find("sIMCaLL")==P(extra[3]));
    }
    static void RemoveExtra() {
        for (auto& c:extra) Call(0x861e90,{},{P(c)});
        Check(!Find("SimCall"));
    }
    static void Finish() {
        for (U i=count;i;--i) Call(vars[i-1].finish);
        Check(!W(0x18f96ac));
        U x[5]{},y[5]{};
        Call(0x631af0,{P("dupe"),1},{P(x),1});
        Call(0x631af0,{P("Dupe"),1},{P(y),2});
        Check(Find("dupe")==P(y));
        Call(0x62aeb0,{P(y)});
        Check(!Find("dupe"));
        Call(0x62aea0,{P(x)});
        Call(0x62ac50,{P("abstract"),1},{P(x)});
        Check(Call(0x62ac80,{0,P(x)})==P(x));
        Call(0x861e90,{},{P(x)});
        Call(0x634720,{P(x),P("flag")},{1});
        Call(0x6347a0,{P(y),P("word")},{U(-740)});
        Dump(P(x),0);Dump(P(y),1);
        for (U p:{P(x),P(y)}) Call(Slot(p,0),{0,p},{0});
        Call(0x862b00);
        Check(Find("sim_TestVarUByte")==0x18e48a0);
        Call(0x862250);
        Text t{};
        stats32::Init(t,"long string used by a simulation setting");
        Call(0x862cb0,{0,0,0,0,P(&t)});
        Check(!t.size && t.capacity==15);
        Call(0x10b1370);
    }
    static void Dump(U v,U type) {
        U ref[2]{};
        auto p=Call(Slot(v,2),{0,v});
        Call(Slot(v,3),{0,v},{P(ref)});
        Check(p==v+8 && ref[0]==p && ref[1]==types[type]);
        Output(reinterpret_cast<const char*>(Call(Slot(ref[1],3),{0,ref[1]})));
        if (type==4) Output(reinterpret_cast<const Text*>(p)->c_str());
        else Number(type==0 || type==3 ? W(p)&255:W(p));
    }
    void Catalog() {
        for (U i=0;i<count;++i) {
            auto& v=vars[i];
            auto* name=reinterpret_cast<const char*>(W(v.object+4));
            auto c=Find(name);
            Check(c==v.object && Call(Slot(c,1),{0,c})==c && W(c+12)==i);
            Output(name);
            Number(W(c+8)&255);
            U obj=Call(0x87a370,{0,0,0,0,0,Get()},{c});
            Check(obj==Call(0x87a370,{0,0,0,0,0,Get()},{c}));
            Dump(obj,v.type);
        }
        std::puts("");
    }
    void Run(const char* text,U i) {
        Field(0x954)=i%4<2?i%2:0xff;
        *reinterpret_cast<unsigned char*>(Get()+0x906)=(i/5)%2;
        Call(0x861fa0,{},{Get(),P(text),i,~i,i*7});
    }
    void Trace() {
        U n=(Field(0xa00)-Field(0x9fc))/4;
        Number(n);
        for (U i:{0u,1u,4u,39u,40u,41u,42u,43u,count,count+1,count+2}) {
            U obj=i<n?W(Field(0x9fc)+i*4):0;
            if (obj) Dump(obj,i<count?vars[i].type:i-count);else std::putchar('.');
        }
        for (U p=Field(0x90c);p!=Field(0x910);p+=4) Number(W(p));
        for (U p=Field(0xaac);p!=Field(0xab0);p+=sizeof(Text)) {
            Output(reinterpret_cast<const Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Field(0xab0)=Field(0xaac);
        U digest[4];
        Call(0xb7fcd0,{0,0,0,0,Get()+0x58,P(digest)});
        for (U x:digest) Number(x);
    }
};
} // namespace simcon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    console32::SetupCommands();
    int result;
    {
        console32::Handler handler(1,[](uint32_t,const char* s){ simcon::Output(s); });
        handler.Add();
        result=simcon::Cases<simcon::Original>(argc>1?std::atoi(argv[1]):512);
    }
    console32::FinishCommands();
    return result;
}
