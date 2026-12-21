#include "orig32.h"
namespace spatial { struct Area { std::uint16_t x,y,width,height; }; }
#include "../spatial_fixture.h"

namespace spatial {
using U=std::uint32_t;
struct Entry { Area area;U owner,visited,flags; };
struct Grid {
    U width,height,mask,shift;
    U layers[3],head,count,pad;
    U blocks,end,capacity;
};
struct ResultList { Entry **begin,**end,**capacity,**original,*data[3]; };
static_assert(sizeof(Grid)==0x34 && sizeof(Entry)==0x14 && sizeof(ResultList)==28);
static Grid grid{};
static bool embedded=false;
static Entry items[Entries];
static ResultList result{};
static Box* __thiscall GetBox(U,Box* out) { *out=Bounds();return out; }
static int __cdecl Move(void* to,U n,const void* src,U size) {
    Check(n>=size);
    std::memmove(to,src,size);
    return 0;
}
static void Begin(unsigned w,unsigned h) {
    embedded=!embedded;
    if (embedded) Check(Call(0x83ecb0,{h,w},{P(&grid)})==P(&grid));
    else Check(Call(0x52e390,{h,w,0,0,P(&grid)})==P(&grid));
    Parameters(grid.width,grid.height,grid.mask,grid.shift);
    result.begin=result.end=result.original=result.data;
    result.capacity=result.data+3;
}
static void End() {
    Call(0x52edc0,{0,0,0,0,P(&result)});
    Call(embedded ? 0x83ecd0 : 0x52e480,{0,0,0,0,P(&grid)});
    Check(!grid.blocks && !grid.end && !grid.capacity);
}
static void Add(unsigned i,unsigned flags) {
    Call(0x52eb00,{P(items+i)},{P(&grid),flags});
}
static void Remove(unsigned i) { Call(0x52ebb0,{P(items+i)}); }
static void State() { Storage((grid.end-grid.blocks)/4,grid.count); }
static Area Convert(gpg::Rect2i r) {
    Area a{};
    Call(0x52e110,{P(&a),0,P(&r)});
    return a;
}
static Area Convert(gpg::Rect2f r) {
    Area a{};
    Call(0x52e1b0,{P(&a),0,P(&r)});
    return a;
}
static Area Convert(const Box& b) {
    Area a{};
    Check(Call(0x52e250,{P(&b)},{P(&a)})==P(&a));
    return a;
}
static Area Update(unsigned i,int mode,const Box& b) {
    U slot=P(reinterpret_cast<void*>(GetBox)),source=P(&slot);
    bound=b;
    if (!mode) Call(0x52ecb0,{P(items+i)},{P(&b)});
    else Call(0x52ec10,{P(items+i),mode==1?P(&source):0});
    return items[i].area;
}
static void Rectangle(Area a,unsigned mask) {
    Call(0x52e680,{P(&a),0,0,0,P(&result)},{P(&grid),mask});
}
static void Line(Point from,Point to,unsigned mask) {
    Call(0x52e880,{P(&to),0,0,0,P(&result)},{P(&grid),mask,P(&from)});
}
static void Result() {
    std::printf("Q%u",unsigned(result.capacity-result.begin));
    for (auto p=result.begin;p!=result.end;++p) {
        Check(*p>=items && *p<items+Entries && !((*p)->visited&255));
        std::printf(".%u",unsigned(*p-items));
    }
    std::putchar(' ');
}
static void Insert() {
    Entry* first[]={items+3,items,items+2};
    auto put=[&](Entry** pos,Entry** a,Entry** b) {
        Call(0x52ef80,{P(&result)},{P(pos),P(a),P(b)});
    };
    put(result.end,first,first+2);
    put(result.begin+1,first+2,first+3);
    Result();
    put(result.begin,first,first+2);
    put(result.end,first+1,first+2);
    Result();
}
} // namespace spatial

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf06600,reinterpret_cast<void*>(std::memset));
    HookJump(0xefde0a,reinterpret_cast<void*>(spatial::Move));
    return spatial::Run(argc>1?unsigned(std::atoi(argv[1])):8192);
}
