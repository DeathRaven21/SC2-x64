#pragma once
#include "sceneimage_fixture.h"

namespace sceneslider {
using sceneimage::U;
using sceneimage::Bits;
using sceneimage::Load;
using sceneimage::Get;
using sceneimage::Draw;
using sceneimage::serial;
inline void Check(bool yes,int line=__builtin_LINE()) {
    if (!yes) { std::fprintf(stderr,"slider %d\n",line); std::abort(); }
}
struct Case : sceneimage::Case {
    int Axis() const { return i%7==2?0:i%7==6?3:1; }
    int Step() const { return (i%11==2?-1:1)*int(1+i%17); }
    float ThumbWidth() const { return 6.25f+float(i%41)*.75f; }
    float ThumbHeight() const { return 8.5f+float(i%23)*.5f; }
    bool OtherCapture() const { return i%5==2; }
    bool Broken() const { return i%8==4; }
    const char* Tile(U j) const {
        constexpr const char* names[]={"track","normal","pressed","long_over_texture_name.dds"};
        if ((!j || Broken()) && (i+j*31)%9==1) return "";
        if ((!j || Broken()) && (i+j)%5==1) return "missing";
        return names[j];
    }
    Bytes Make() const {
        uiscene::Packed p;
        p.Space(152);Put(p.raw,0,1280);Put(p.raw,4,720);
        U pos=p.Space(140),rect=p.Space(28);
        Put(p.raw,96,1);p.Link(100,pos);
        p.Link(pos+16,rect);p.String(pos+20,"fixture");p.String(pos+24,"");
        Put(p.raw,pos+28,9);Put(p.raw,pos+32,1);
        for (U j=0;j<4;++j) p.String(pos+108+4*j,Tile(j));
        Put(p.raw,pos+124,Bits(Opacity()));Put(p.raw,pos+128,U(Axis()));
        Put(p.raw,pos+132,U(Step()));Put(p.raw,pos+136,Color());
        for (U j=0;j<7;++j) Put(p.raw,rect+4*j,Bounds()[j]);
        return p.Finish();
    }
};
inline Case config{};
inline void State(U track,U thumb,U opacity,U color,int step,int axis,int index,int state,bool pressed,int capture) {
    std::printf(" [%u/%u %08x.%08x %d.%d.%d s%d.%d.%d]",track,thumb,opacity,color,
                step,axis,index,state,pressed,capture);
}
struct Box { int x0,x1,y0,y1; };
inline void Limit(Box r,int maximum) {
    std::printf(" (%d,%d,%d,%d) %d",r.x0,r.x1,r.y0,r.y1,maximum);
}
template<class Probe> int Run(int argc,char** argv) {
    auto n=argc>1?U(std::atoi(argv[1])):256;
    (void)&uiscene::Generate;
    for (U i=0;i<n;++i) {
        config={{i}};
        serial=0;
        std::printf("%u",i);
        Probe p;
        p.Report();p.Render();
        p.SetState(int(i%6)-2);p.Report();p.SetState(0);
        if (!config.Broken()) {
            auto area=p.Measure();
            auto event=[&](U type,U key,float x,float y) {
                Check(!p.Event(type,key,x,y));
                p.Report();
            };
            event(1,0,float(area.x0),float(area.y0));
            event(1,0,float(area.x1)+1,float(area.y1));
            event(1,0,float(area.x1),float(area.y1));
            event(2,0,0,0);
            event(5,i%3,float(area.x0),float(area.y1));
            event(5,2,float(area.x1),float(area.y0));
            event(1,0,73.5f,81.25f);
            p.Measure();p.Render();
            event(4,1,-150,-75);
            event(1,0,2000,2700);
            p.Measure();
            event(1,0,-12,-38);
            event(7,i%3,-120,72);
            event(6,1,75,40);
            event(5,1,5000,5000);
            event(7,2,0,0);
            event(8,0,20,25);
        }
        p.SetState(2);
        p.Render();
        std::putchar('\n');
    }
    return 0;
}
} // namespace sceneslider