#include "bvser.h"
#include "spatial_entities.h"
#include "../positionquery_fixture.h"

namespace position {
using bvser32::Word;
struct Original {
    Byte data[width*width]{};
    struct Layer {
        std::uint16_t w=width,h=width;
        U spare=0,origin=0;
        Byte* grid=nullptr;
    } layer;
    U ptr=P(&layer),holders[2]{0,P(&ptr)},catalog[5]{0,P(holders),P(holders+2)},owner=P(catalog);
    U sim[0x940/4]{},brain[0xf8/4]{},query=0;
    Original() {
        Grid(data);
        layer.grid=data;
        sim[0x92c/4]=P(&owner);
        brain[0xcc/4]=P(sim);
        Word(0x18ca52c)=P(sim);
        Call(0x630580,{0,0,0,0,P(brain)});
        query=brain[0xd8/4];
        Call(0x630580,{0,0,0,0,P(brain)});
        Require(query && query==brain[0xd8/4] && Word(query)==0x137fb24 && Word(query+0x30)==P(brain));
        Require(!Word(query+4) && !Word(query+8) && !Word(query+12));
    }
    ~Original() {
        Call(0x856190,{},{query});
        Call(0xbbc8a0,{},{query});
        Word(0x18ca52c)=0;
    }
    void Reset() {
        auto old=*reinterpret_cast<Point*>(query+4);
        Require(query==Call(0x6305f0,{0,0,0,0,0,P(brain)}));
        Require(Word(query+0x14)==Word(query+0x18) && Word(query+0x24)==Word(query+0x28));
        Require(!std::memcmp(&old,reinterpret_cast<void*>(query+4),12));
    }
    void Set(const std::vector<Point>& points) {
        U data=P(points.data()),end=data+12*points.size(),v[]{0,data,end,end};
        Require(Call(0x857c90,{query+0x10},{P(v)})==query+0x10);
        Require(Call(0x857c90,{query+0x10},{query+0x10})==query+0x10);
    }
    void Sort(Point center) { Call(0x856260,{query},{P(&center)}); }
    void ShowOrder() {
        for (U p=Word(query+0x14);p!=Word(query+0x18);) {
            U ptr=Call(0x857ee0,{P(&p)});
            Require(ptr==p);
            std::printf(" %u",U(reinterpret_cast<Point*>(ptr)->y));
            Call(0x857ef0,{P(&p)});
            Require(p==ptr+12);
        }
    }
    void Radius(U fn,Point p,float radius) {
        Regs regs{};
        regs.xmm3=Bits(radius);
        Call(fn,regs,{query,P(&p)});
    }
    void Within(Point origin,float r) { Radius(0x857380,origin,r); }
    void Outside(Point origin,float r) { Radius(0x8574c0,origin,r); }
    void Unrestricted(Point p) { Call(0x8575c0,{0,0},{query,P(&p)}); }
    void Reachable(Point p,int mode) { Call(0x8576f0,{0,U(mode)},{query,P(&p)}); }
    void Copies(Point p) {
        U vec[4]{},first[8]{},second[8]{},third[8]{};
        Call(0x857dd0,{P(vec)});
        auto count=Call(0x857e20,{0,query+0x20});
        Require(count>=2 && count<=4);
        for (U i=0;i<count;++i) {
            U src=Call(0x857e30,{i,query+0x20});
            Require(Call(0x857f00,{src,0,0,0,P(first)})==P(first));
            Require(Call(0x85b490,{0,P(first),P(second)})==P(second));
            Call(0x85b520,{0,0,0,0,P(first),P(second)});
            Call(0x85d430,{0,0,P(second)},{P(third)});
            Call(0x857e40,{0,0,P(first),0,0,P(vec)});
            Call(0x856660,{0,0,0,0,P(first)});
            Call(0x857f30,{0,0,0,0,P(second)});
            Call(0x85b470,{0,0,0,0,P(third)});
            Require(!first[0] && !second[0] && !third[0]);
        }
        Require(Call(0x857e20,{0,P(vec)})==count);
        for (U i=0;i<count;++i) {
            U src=Call(0x857e30,{i,P(vec)});
            U result=Call(0x858e40,{0,src},{Bits(p.x),Bits(p.y),Bits(p.z)});
            std::putchar(result&255 ? '1':'0');
        }
        Call(0x857ea0,{0,0,0,0,P(vec)});
        Require(vec[1]==vec[2]);
        Call(0x857de0,{0,0,0,0,P(vec)});
        Require(!vec[1] && !vec[2] && !vec[3]);
    }
    void Select() {
        Call(0x856550,{0,0,0,0,query});
        Print(*reinterpret_cast<Point*>(query+4));
    }
};
} // namespace position
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    spatial32::Prepare();
    return position::Cases<position::Original>(argc,argv);
}
