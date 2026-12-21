#include "orig32.h"
#include "../intelgrid_fixture.h"

namespace intelgrid {
struct Record { Vector3 position; float radius; int ticks; };
struct Grid {
    U heights[3]{},map[1]{},data[9]{};
    U self=P(data),queue=P(data+4);
    Grid(int width,int height,int step) {
        heights[1]=width+1;
        heights[2]=height+1;
        map[0]=P(heights);
        Check(Call(0x53b050,{P(map)})==U(width) && Call(0x53b060,{P(map)})==U(height));
        Check(Call(0x53b890,{},{self,P(map),U(step)})==self);
        Check(data[0]==P(map) && data[8]==U(step));
        U cells[3]{};
        Check(Call(0x53b9e0,{U(width),U(height),0,0,P(cells)})==P(cells));
        Check(cells[1]==U(width) && cells[2]==U(height));
        for (int i=0;i<width*height;++i) Check(!reinterpret_cast<int8_t*>(cells[0])[i]);
        Call(0x53ba10,{P(cells)});
        Call(0x53bf60,{U(width),U(height),0,0,P(cells)});
        Check(cells[1]==U(width) && cells[2]==U(height));
        Call(0x53ba10,{P(cells)});
        Call(0x53ba60,{queue});
    }
    ~Grid() {
        Call(0x53ba70,{0,0,0,0,queue});
        Check(!data[5] && !data[6] && !data[7]);
        Call(0x53ba10,{self+4});
    }
    int Width() { return int(Call(0x53ba20,{self+4})); }
    int Height() { return int(Call(0x53ba30,{self+4})); }
    int8_t& Cell(int x,int z) {
        return *reinterpret_cast<int8_t*>(Call(0x53ba40,{0,self+4},{U(x),U(z)}));
    }
    void Coordinates(Vector3 p,int step) {
        int pair[2]{};
        Check(Call(0x53afd0,{0,P(pair),0,0,P(&p)},{U(step)})==P(pair));
        Print(pair);
    }
    void Apply(Vector3 p,int r,bool add) { Call(0x53b6b0,{U(r),P(&p)},{self,U(add)}); }
    void Add(Vector3 p,U radius) { Call(0x53b7d0,{radius,self},{P(&p)}); }
    void Remove(Vector3 p,U radius) { Call(0x53b7f0,{radius,self},{P(&p)}); }
    void Delay(Vector3 p,U radius,float delay) {
        Call(0x53b810,{P(&p)},{self,radius,floats::Bits(delay)});
    }
    void Advance(int ticks) { Call(0x53b920,{0,0,0,0,0,self},{U(ticks)}); }
    void TraceQueue() {
        U it=0,end=0;
        Call(0x53baa0,{P(&it),queue});
        Call(0x53bab0,{P(&end),queue});
        Check(it==data[5] && end==data[6]);
        U count=Call(0x53bfc0,{queue});
        Check(count<=Call(0x53bf80,{0,queue}));
        Check((Call(0x53bac0,{queue})&255)==!count);
        Print(count);
        for (U i=0;Call(0x53bf40,{P(&it),0,P(&end)})&255;++i) {
            Check(i<count && Call(0x53bfe0,{i,queue})==it);
            Check(Call(0x53bbb0,{P(&it)})==it && Call(0x53bf20,{P(&it)})==it);
            Print(*reinterpret_cast<const Record*>(it));
            Call(0x53bf30,{P(&it)});
        }
    }
};
} // namespace intelgrid

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (uint32_t fn:{0x53b880,0x53b9d0,0x53bf50}) Call(fn);
    return intelgrid::Run<intelgrid::Grid>(argc,argv);
}
