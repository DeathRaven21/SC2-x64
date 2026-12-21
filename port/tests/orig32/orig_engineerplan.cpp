#include "child_plan.h"

namespace commandplan {
struct Engineers {
    inline static constexpr Descriptor descriptions[]{
        {0x1560d20,0x48,0x13852a4,0,0,0x8cb620,0x8cade0,0x8cb720,0x8cb770,
         0x8cb570,0x8cb550,0x8cb4d0,true},
        {0x1560f6c,0x50,0x1385464,0,0,0x8ce640,0x8ce0f0,0x8ce740,0x8ce790,
         0x8ce590,0x8ce570,0x8ce4f0,true},
        {0x156106c,0x40,0x13854d4,0,0,0x8cf090,0x8cecb0,0x8cf180,0x8cf200,
         0x8cefe0,0x8cefc0,0x8cef40,false,false,0x8cf400},
        {0x1561218,0x58,0x138555c,0,0,0x8d0ae0,0x8cf700,0x8d0d10,0x8d0e30,
         0x8d0a10,0x8d09d0,0x8d08d0,true},
        {0x1561248,0x5c,0x13855a8,0,0,0x8d0c10,0x8d00e0,0x8d0db0,0x8d0f40,
         0x8d0a30,0x8d09f0,0x8d0950,true},
        {0x1561354,0x48,0x138561c,0,0,0x8d3080,0x8d29a0,0x8d3180,0x8d31d0,
         0x8d2fd0,0x8d2fb0,0x8d2f30,true}
    };
    static void Register() {
        squad32::CheckHelper(0x18e6f5c,0x8cade0,0x8cadf0,0x8cae00,0x8cb4f0,0x8cae30,0x8cae60);
        squad32::CheckHelper(0x18e70cc,0x8ce0f0,0x8ce100,0x8ce110,0x8ce510,0x8ce140,0x8ce170);
        squad32::CheckHelper(0x18e70e4,0x8cecb0,0x8ced00,0x8ced10,0x8cef60,0x8ced40,0x8ced70);
        squad32::CheckHelper(0x18e71c4,0x8cf700,0x8cf710,0x8cf720,0x8d08f0,0x8cf750,0x8cf780);
        squad32::CheckHelper(0x18e723c,0x8d00e0,0x8d00f0,0x8d0100,0x8d0970,0x8d0130,0x8d0160);
        squad32::CheckHelper(0x18e72bc,0x8d29a0,0x8d29b0,0x8d29c0,0x8d2f50,0x8d29f0,0x8d2a20);
        for (U fn:{0x1082030,0x1082050,0x1082150,0x1082170,0x10821c0,0x10821e0,
                   0x1082230,0x1082250,0x1082290,0x10822b0,0x1082320,0x1082340,0xb661b0}) Call(fn);
        const U blank[]{0x8cab70,0x8cde60,0x8cead0,0x8cf490,0x8cfe70,0x8d2730};
        for (U k=0;k<6;++k) {
            auto& d=descriptions[k];
            U data[24]{};
            Require(Call(blank[k],{0,0,0,0,P(data)})==P(data));
            Require(data[0]==d.vft && !data[3] && !data[4]);
            Call(Word(Lookup(d.descriptor)+0x5c),{},{P(data)});
        }
        U parent[16]{},child[16]{};
        Require(Call(0x8ceae0,{P(parent),0,0,0,P(child)})==P(child));
        Require(child[10]==P(&parent[15]) && child[0]==descriptions[2].vft && !child[3]);
        Call(0x8ceaf0,{P(child)});
    }
    static void Finish() {
        for (U fn:{0x10b4740,0x10b46e0,0x10b4690,0x10b4630,0x10b4600,0x10b45a0,
                   0x10b4550,0x10b44f0,0x10b44a0,0x10b4440,0x10b4310,0x10b42b0}) Call(fn);
    }
    template<class Slot,class Link>
    static void Fields(U p,Case d,bool read,Slot slot,Link link) {
        if (d.Kind()!=2) link(0x40,0);
        if (d.Kind()==1) link(0x48,1);
        if (d.Kind()==3 || d.Kind()==4) {
            U offset=d.Kind()==3 ? 0x48:0x50;
            for (float f:{d.Scalar()+3.f,-d.Scalar(),d.Scalar()*.5f}) {
                U bits;
                std::memcpy(&bits,&f,4);
                slot(offset,bits);
                offset+=4;
            }
            if (d.Kind()==3) slot(0x54,read ? 0:d.i+1);
            if (d.Kind()==4) {
                if (read) slot(0x48,0);
                else if (auto builder=Word(p+0x40)) {
                    // Unit +4 is the IUnit head, Entity starts at Unit +8.
                    Call(0x664000,{p+0x48,builder+4});
                    Require(Word(p+0x48)==builder+8);
                }
            }
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::Engineers>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):768,"engineerplan32.tmp");
}
