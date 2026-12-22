#include "debug_draw.h"
#include <new>

namespace debugdraw {
using floats::Bits;

template<class T> static auto& Storage() {
    struct Block { T items[2]; };
    void* p=std::malloc(sizeof(Block));
    if (!p) std::abort();
    return (::new(p) Block{})->items;
}
template<class T> static void Release(U address,Vector<T>& items) {
    Call(address,{0,0,0,0,P(&items)});
    if (items.begin || items.end || items.cap) std::abort();
}

void Test(const Case& t,int i) {
    struct Ref { U vt; int count; } first{0,1},second{0,1};
    Ref* dst=i%3==0 ? nullptr : &first;
    Ref* src=i%4==0 ? nullptr : i%4==1 ? &first : &second;
    if (dst) ++dst->count;
    if (src) ++src->count;
    Call(0x4580e0,{P(&src),0,0,0,0,P(&dst)});
    std::printf("%d/%d/%d ",first.count,second.count,dst==src);
    Queue q{};
    U p=P(&q),a=P(&t.origin),x=P(&t.x),y=P(&t.y),z=P(&t.z);
    struct Terrain { const uint16_t* data; int width,height; } h{t.heights,t.width,t.height};
    auto dump=[&](char tag) {
        Dump(tag,q.lines.begin,q.lines.end);
        q.lines.end=q.lines.begin;
    };
    floats::Print(CallF(0x4555e0,{0,P(&h)},{Bits(t.start.x),Bits(t.start.y)}));
    floats::Print(CallF(0x4555e0,{0,P(&h)},{Bits(t.end.x),Bits(t.end.y)}));
    Call(0x455460,{x,a,0,0,0,p},{t.color,t.other});
    Call(0x4554c0,{y,0,t.color,0,0,p},{a});
    Call(0x4554c0,{z,0,t.other,0,0,p},{a});
    Call(0x455460,{y,z,0,0,0,p},{t.other,t.color});
    Call(0x4554c0,{x,0,t.other,0,0,p},{y});
    Segment line{t.y,t.z,t.color,t.other};
    Call(0x458370,{0,P(&line)},{p,P(q.lines.begin+i%5)});
    dump('l');
    Call(0x4557a0,{P(&t.end),P(&t.start)},{p,t.color,P(&h)});
    dump('t');
    Call(0x455920,{0,0,0,0,x,a},{p,y,t.color,t.segments});
    dump('e');
    Call(0x455ac0,{0,P(&t.normal)},{p,a,Bits(t.r),t.color,t.segments});
    dump('c');
    Call(0x455ba0,{},{p,a,P(&t.normal),Bits(t.r)});
    dump('s');
    Call(0x455dc0,{p},{a,P(t.rotation),Bits(t.r)});
    dump('a');
    Vec box[]{t.origin,t.x,t.y,t.z,t.extent};
    Call(0x455fb0,{p,0,0,0,P(box)},{t.color});
    dump('b');
    Call(0x456a40,{x,0,0,0,p},{a,y,P(&t.spacing),P(&t.columns),t.color});
    dump('g');
    Call(0x456d10,{0,0,0,0,P(&h),t.other},{p,Bits(t.start.x),Bits(t.start.y),
                                           Bits(t.end.x),Bits(t.end.y),P(&t.spacing)});
    dump('G');
    Call(0x456df0,{z,0,0,0,0,p},{a,Bits(t.angle),Bits(t.speed),Bits(t.gravity),t.color});
    dump('p');
    Call(0x457000,{x,z,0,0,0,p},{a,y});
    Dump('P',q.lines.begin,q.lines.end);
    auto& labels=Storage<Label>();
    auto& world=Storage<World>();
    Screen screen[1]{};
    Quad quads[1]{};
    stats32::Init(labels[0].text,"short");
    stats32::Init(labels[1].text,"second long projected label");
    stats32::Init(world[0].text,"a long world-space string");
    stats32::Init(world[1].text,"last");
    stats32::Init(screen[0].text,"persistent");
    Init(q.labels,labels);
    Init(q.world,world);
    Init(q.screen,screen);
    Init(q.quads,quads);
    if (i%2) {
        U out=0;
        Call(0x458220,{0,0,0,0,0,P(&q.labels)},{P(&out),P(labels),P(labels+1)});
        Call(0x458290,{0,0,0,0,0,P(&q.world)},{P(&out),P(world),P(world+1)});
        std::printf("%s %s\n",labels[0].text.c_str(),world[0].text.c_str());
    }
    Call(0x457e00,{0,0,0,0,p});
    Call(0x457e00,{0,0,0,0,p});
    AfterClear(U(q.lines.end-q.lines.begin),U(q.labels.end-labels),U(q.world.end-world),
               U(q.screen.end-screen),U(q.quads.end-quads));
    stats32::Take(screen[0].text);
    if (i%3) {
        stats32::Init(labels[0].text,"short");
        stats32::Init(labels[1].text,"second long projected label");
        stats32::Init(world[0].text,"a long world-space string");
        stats32::Init(world[1].text,"last");
        Init(q.labels,labels);
        Init(q.world,world);
    }
    Release(0x880670,q.world);
    Release(0x880620,q.labels);
    Release(0x8805e0,q.lines);
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return debugdraw::Run(argc,argv);
}
