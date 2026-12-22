#pragma once
#include "sceneimage_fixture.h"
#include "editdraw_fixture.h"

namespace scenescroll {
using sceneimage::U;
using sceneimage::Bits;
using sceneimage::Load;
using sceneimage::Get;
using sceneimage::Draw;
using sceneimage::serial;
inline void Check(bool yes,int line=__builtin_LINE()) {
    if (!yes) { std::fprintf(stderr,"scroll %d\n",line); std::abort(); }
}
using Range=std::array<float,4>;
struct Case : sceneimage::Case {
    int Axis() const { return i%5==1?1:0; }
    bool Target() const { return i%13!=2; }
    bool Custom() const { return i%4==2; }
    bool Page() const { return i%7!=1; }
    bool OtherCapture() const { return i%5==4; }
    float Cap(U id) const { return 2.25f+float((i+id*13)%23); }
    const char* Tile(U j) const {
        constexpr const char* names[]={"track","up","down","normal_tile",
            "pressed_top_long_name","pressed_end","pressed","over_up","over_end","over"};
        if ((i+j*3)%23==4) return "";
        if ((i+j)%31==11) return "missing";
        return names[j];
    }
    Range Limits() const {
        switch ((i/3)%6) {
        case 0:return {-10,55,2,37};
        case 1:return {6,5,1,3};
        case 2:return {0,1024,float(i%256),float(i%256+3)};
        case 3:return {0,0,0,0};
        case 4:return {0,10,-2,12};
        default:return {0,4,1,3};
        }
    }
    Bytes Make() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(164),rect=p.Space(28);
        Put(p.raw,72,1);p.Link(76,pos);
        p.Link(pos+16,rect);p.String(pos+20,"fixture");p.String(pos+24,"");
        Put(p.raw,pos+28,9);Put(p.raw,pos+32,1);
        Put(p.raw,pos+108,42);
        p.String(pos+112,Tile(0));Put(p.raw,pos+116,Bits(Opacity()));
        for (U j=0;j<9;++j) p.String(pos+124+4*j,Tile(j+1));
        Put(p.raw,pos+160,Color());
        for (U j=0;j<7;++j) Put(p.raw,rect+4*j,Bounds()[j]);
        if (Target()) {
            U row=p.Space(108);
            Put(p.raw,16,1);p.Link(20,row);
            p.Link(row+16,rect);p.String(row+20,"target");p.String(row+24,"");
            Put(p.raw,row+28,42);Put(p.raw,row+32,1);
        }
        return p.Finish();
    }
};
inline Case config{};
inline Range Query(int axis) { std::printf(" q%d",axis);return config.Limits(); }
inline void Move(char kind,int axis,float v) { std::printf(" %c%d.%08x",kind,axis,Bits(v)); }
inline void State(U track,U head,U tail,U middle,U opacity,U color,U names,U widgets,bool target,
                  int visual,U pos,U first,bool dragging,int capture) {
    std::printf(" [%u/%u.%u.%u %08x.%08x %u.%u t%d %d %08x.%08x %d.%d]",
        track,head,tail,middle,opacity,color,names,widgets,target,visual,pos,first,dragging,capture);
}
template<class Probe> int Run(int argc,char** argv) {
    auto n=argc>1?U(std::atoi(argv[1])):256;
    (void)&geometry::Digest;
    (void)&uiscene::Generate;
    for (U i=0;i<n;++i) {
        config={{i}};
        serial=0;
        std::printf("%u",i);
        Probe p;
        p.Report();p.Refresh();p.Report();p.Finish();p.Report();
        p.Render();
        p.SetState(int(i%6)-2);p.Report();p.SetState(0);
        auto event=[&](U type,U key,float x,float y,int wheel=0) {
            bool result=p.Event(type,key,x,y,wheel);
            std::printf(" =%d",result);
        };
        event(1,0,100,35);
        event(2,0,-20,-30);
        event(5,2,80,72);
        event(5,1,-25,-13);
        event(4,0,-80,-72);
        event(2,1,80,72);
        p.Report();
        event(8,1,80,72,120);
        event(8,1,80,72,-120);
        event(8,1,80,72);
        event(7,2,80,72);
        event(5,1,77,75);
        event(1,0,79,80);
        event(1,0,-10,-50);
        event(4,0,30,20);
        event(2,0,35,24);
        p.Report();
        p.Render();
        event(7,1,17,2);
        event(6,1,150,117);
        event(5,1,150,155);
        event(1,0,18,174);
        event(7,0,98,32);
        event(2,0,410,340);
        event(21,0,80,72);
        p.Report();
        std::putchar('\n');
    }
    return 0;
}
} // namespace scenescroll