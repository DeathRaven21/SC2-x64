#pragma once
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cwchar>

namespace bitmapctrl {
static unsigned trial;
static int tileW[4],tileH[4],clientW,clientH;
static void Check(bool ok) { if (!ok) { std::fprintf(stderr,"bitmapctrl %u\n",trial);std::abort(); } }
static void Create(bool button,unsigned parent,int id,unsigned image,int x,int y,int w,int h,
                   unsigned style,const wchar_t* name) {
    Check(!std::wcscmp(name,button?L"button":L"panel"));
    std::printf("%c%u,%d,%u,%d,%d,%d,%d,%x ",button?'B':'P',parent,id,image,x,y,w,h,style);
}
static void Draw(unsigned image,int x,int y,bool mask) {
    std::printf("%u(%d,%d,%d)",image,x,y,mask);
}
static void Update(char op,bool checked,unsigned normal,unsigned selected,
                   unsigned a,unsigned b,unsigned c) {
    std::printf("%c%d%u%u/%u%u%u ",op,checked,normal,selected,a,b,c);
}
static void CheckImages();
static void Tile(unsigned i,int x,int y,int w,int h);
static void Panel(unsigned parent,int index);
static void Button(unsigned parent,int id,unsigned normal,unsigned selected);
static int Run(unsigned count) {
    for (;trial<count;++trial) {
        for (unsigned i=1;i<4;++i) {
            tileW[i]=3+int((trial*31+i*7)%19);
            tileH[i]=3+int((trial*17+i*2)%17);
        }
        clientW=int(trial*57%39)-3;
        clientH=int(trial*83%45)-4;
        CheckImages();
        Tile(1+trial%3,int(trial%13)-6,int(trial%9)-7,clientW,clientH);
        Panel(trial+4,int(trial%5)-1);
        Button(trial+5,int(trial%11)-2,trial%4,trial/4%4);
        std::puts("");
    }
    return 0;
}
} // namespace bitmapctrl
