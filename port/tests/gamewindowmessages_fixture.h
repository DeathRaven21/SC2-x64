#pragma once
#include "../include/gpg/Display.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace frameevents {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Case {
    U seed;
    bool Renderer() const { return (seed&31)!=13; }
    bool Client() const { return (seed&15)!=10; }
    bool Configuring() const { return (seed&7)==1; }
    bool Maximized() const { return seed&8; }
    bool Fullscreen() const { return seed&4; }
    int Option() const { return int(seed/8%4)-1; }
    U Status() const { return seed/32%3; }
    int Width() const { return int(seed%2600)-170; }
    int Height() const { return int(seed/12%1800)-90; }
    gpg::gal::DeviceContext Display() const {
        gpg::gal::DeviceContext mode(gpg::gal::DeviceContext::D3D9);
        mode.adapter=seed%5;
        mode.vsync=seed&2;
        for (U i=0;i<1+((seed/64)%3==1);++i) {
            auto& head=mode.heads.emplace_back();
            head.fullscreen=i?!Fullscreen():Fullscreen();
            head.mode={1280+200*i,720+50*i,60+15*i};
            head.sampleQuality=seed%6;
            head.adapterName="simulated output "+std::to_string(i);
            head.modes.push_back({1024,768,75});
        }
        return mode;
    }
};
inline Case current;
inline int width,height;
inline void Client(int& w,int& h) { w=width;h=height;std::printf(" G%d,%d",w,h); }
inline void Set(int w,int h) {
    // The platform may round the actual size. Saved preferences must
    // use the second query, not the originally requested size.
    width=w+int(current.seed&1);
    height=h+int((current.seed>>1)&1);
    std::printf(" S%d,%d",w,h);
}
inline void Size(int x,int y,int w,int h,U flags) {
    Check(x==-1 && y==-1 && !flags);
    std::printf(" W%d,%d",w,h);
}
inline void Context() { std::putchar('c'); }
inline U Status() { std::printf(" ?%u",current.Status());return current.Status(); }
inline void Blank() { std::putchar('b'); }
inline void BlankFrames(bool state) { std::printf(" B%d",state); }
inline void Command(const char* text) { std::printf(" %s",text); }
inline U Handler(char tag,U message,U w,U l) {
    std::printf(" %c%x:%x:%x",tag,message,w,l);
    return (U(tag)<<24)^message^w^l;
}
inline int Option(const char* key) {
    Check(!std::strcmp(key,"lock_fullscreen_cursor_to_window"));
    auto value=current.Option();
    std::printf(" lock%d",value);
    return value;
}
inline void Bounds() { std::putchar('g'); }
inline void Clip(int x0,int y0,int x1,int y1) { std::printf(" clip%d,%d,%d,%d",x0,y0,x1,y1); }
inline void Release() { std::printf(" free"); }
template<class Mode> void Reset(const Mode& mode) {
    std::printf(" R%u,%d",mode.adapter,int(mode.vsync));
    for (const auto& h:mode.heads) {
        auto m=h.mode;
        std::printf(":%u,%u,%u,%u,%s",m.width,m.height,m.refresh,h.sampleQuality,h.adapterName.c_str());
    }
}
inline void State(U result,bool resizing,bool maximized,bool active) {
    std::printf("=%x/%d%d%d",result,resizing,maximized,active);
}
inline void Prefs(int w,int h,bool max) { std::printf(" P%d,%d,%d",w,h,max); }

template<class Player>
int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):64;
    Player player;
    for (int i=0;i<count;++i) {
        current={U(i)*2654435761u};
        width=current.Width();
        height=current.Height();
        std::printf("%d",i);
        player.Begin(current);
        auto send=[&](bool fallback,U message,U w,U l=0) { player.Send(fallback,message,w,l); };
        send(false,0x1c,1);
        send(false,0x112,0xf100);
        send(true,0x112,0xf100,current.seed&1);
        send(true,0x112,0xf000+(current.seed&15));
        send(false,5,current.seed%3);
        send(false,0x232,0);
        player.Stored();
        send(false,5,2);
        player.Stored();
        send(false,5,0);
        player.Stored();
        send(false,0x112,1+current.seed%3);
        send(false,0x1c,0);
        send(true,0x42,current.seed,100);
        player.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace frameevents
