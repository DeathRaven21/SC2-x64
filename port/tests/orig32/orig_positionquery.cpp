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
    void Order(Point center,bool farthest,int mode) {
        U first=Word(query+0x14),last=Word(query+0x18),p=P(&center);
        if (last-first>12) {
            U key=0;
            Call(farthest ? 0x855f60:0x855d20,{P(&key),p});
            Require(key==p);
            std::printf(" %d",int(Call(farthest ? 0x855f70:0x855d30,{0,first+12,first},{P(&key)})&255));
        }
        if (mode==1) Call(farthest ? 0x85a920:0x85a5a0,{},{first,last,0,p});
        else if (mode==2) {
            Call(farthest ? 0x85c670:0x85bb70,{},{first,last,p});
            while (last-first>12) {
                Call(farthest ? 0x860360:0x85fc80,{},{first,last,p});
                last-=12;
            }
        } else Call(farthest ? 0x856470:0x856260,{query},{p});
    }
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
        Require(Call(0x8587f0)==0x7ffffffu && Call(0x858c00)==0x7ffffffu);
        Call(0x858b50);
        U block=Call(0x858b70,{0,count});
        Require(block && Call(0x859640,{0,0,block},{vec[1],vec[2]})==block+32*count);
        Call(0x858800,{0,block+32*count},{block});
        for (U j=0;j<count;++j) Require(!Word(block+32*j));
        Call(0x858b60,{block});
        Require(Call(0x857f00,{vec[1],0,0,0,P(first)})==P(first));
        Call(0x858bf0,{first[0],P(first+2)});
        // Use a source in the same array, including a slot after the insertion.
        for (U i=0;i<14;++i) {
            U size=count+i,at=i%3==0 ? size:i%3==1 ? 0:size/2;
            U src=vec[1]+32*((i*7+1)%size);
            Call(0x858820,{},{P(vec),vec[1]+32*at,src});
            Require(vec[2]==vec[1]+32*(size+1));
            std::printf(" %u/",(vec[3]-vec[1])/32);
            for (U pos=vec[1];pos<vec[2];pos+=32)
                std::putchar(Call(0x858e40,{0,pos},{Bits(p.x),Bits(p.y),Bits(p.z)})&255 ? '1':'0');
        }
        Point points[]{p,{p.z,p.x,p.y},{p.y,p.z,p.x}},dest[3]{};
        Require(Call(0x85d370,{},{P(points),P(points+3),P(dest)})==P(dest+3));
        Require(!std::memcmp(points,dest,sizeof dest));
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
