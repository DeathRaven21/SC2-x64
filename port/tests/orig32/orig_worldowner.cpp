#include "bvser.h"
#include "vector_length.h"
#include "../../include/gpg/Geometry.h"
#include "../worldowner_fixture.h"

namespace worldowner {
using bvser32::Word;
static U NewMap(int width,int height) {
    U map=Call(0xefe00e,{},{0x1578});
    Check(Call(0x626fb0,{0,0,0,0,U(height)},{map,U(width)})==map);
    return map;
}
struct Original {
    U storage[0x218/4]{};
    U self=trial%3==1?Call(0xa970c0):Call(0xa94e50,{},{P(storage)});
    ~Original() {
        if (trial%3==0) Call(0xa94fa0,{},{self});
        else Check(Call(0xa96f00,{0,self},{U(trial%3==1)})==self);
    }
    static void Lifecycle() {
        for (U i=0;i<4;++i) {
            U base[2]{};
            U p=i==3?Call(0xefe00e,{},{8}):P(base);
            Call(0xa96f20,{p});
            Check(Word(p)==0x139e564 && !Word(p+4));
            if (i&1) Word(p+4)=NewMap(8,4);
            if (i<2) Call(0xa94bb0,{0,p});
            else Check(Call(0xa94d40,{0,p},{i&1})==p);
        }
        U textures[3]{};
        Call(0xa97140,{0,0,0,0,P(textures)});
        Check(textures[1] && !textures[2]);
        Call(0xa96f40,{P(textures)});
        Check(!textures[1] && !textures[2]);
        U areas[3]{};
        Check(Call(0xa976b0,{0,0,0,0,P(areas)})==P(areas));
        for (int i=0;i<4;++i) {
            Rect r{i,i+2,3,5};
            Call(0xa97720,{0,P(&r)},{P(areas)});
        }
        U next=0;
        Check(Call(0xa97750,{0,0,0,0,P(areas),P(&next)},{Word(areas[1])})==P(&next));
        Check(next==Word(areas[1]) && Word(next+8)==1 && areas[2]==3);
        Call(0xa985c0,{0,0,0,0,P(areas)});
        Check(Call(0xa97710,{0,P(areas)})&255);
        Call(0xa976d0,{P(areas)});
        Check(!areas[1]);
    }
    template<class Value> void Read(U fn) {
        Value value{};
        Check(Call(fn,{0,self},{P(&value)})==P(&value));
        Print(value);
    }
    void Initial() {
        Check(self && Word(self)==0x139e654 && !Word(self+4));
        Check(Call(0xa95150,{0,self})==self+8 && Call(0xa95160,{0,self})==self+8);
        Check(!Call(0xa96ee0,{0,self}) && !Call(0xa96ef0,{0,self}));
        Check(Call(0xa97710,{0,self+0x1ec})&255);
        auto& path=*reinterpret_cast<stats32::Text*>(self+8+0x48);
        std::printf("%s ",path.c_str());
        Read<gpg::Vector3>(0xa968d0); Read<gpg::Vector4>(0xa96a10); Read<gpg::Vector4>(0xa96a70);
    }
    void Map(int width,int height) {
        U slot=Call(0xa94ba0,{self});
        Check(slot==self+4);
        Word(slot)=NewMap(width,height);
        Read<Rect>(0xa94be0);
    }
    void Add(Rect r) { Call(0xa96150,{0,self},{P(&r)}); }
    void Trace() {
        U list=Call(0xa96140,{0,self}),it=0,end=0;
        Check(list==self+0x1ec);
        Call(0xa976f0,{P(&it),list});
        Call(0xa97700,{P(&end),list});
        Print(Word(list+8));
        for (U i=0;i<Word(list+8);++i) {
            Check(it!=end);
            U value=Call(0xa985b0,{it});
            Check(value==it+8);
            Print(*reinterpret_cast<Rect*>(value));
            it=Word(it);
        }
        Check(it==end);
    }
    static void Limit() {
        vector32::expectedMessage="list<T> too long";
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        U areas[]{0,0,0x0fffffff};
        Call(0xa98650,{0,P(areas)});
        Check(vector32::captured);
    }
};
} // namespace worldowner
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0}) Call(f);
    return worldowner::Run<worldowner::Original>(argc,argv);
}
